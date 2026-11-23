"""Собираем страницы Doxygen или llvm-cov в один HTML-файл."""

import argparse
import base64
import json
import mimetypes
from pathlib import Path


VIEWER = r"""<!doctype html>
<html lang="ru">
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Отчёт по курсовой</title>
<style>
    :root { color-scheme: light dark; }
    body { margin: 0; height: 100vh; display: flex; flex-direction: column; }
    header { font: 14px system-ui; padding: 8px 16px; border-bottom: 1px solid #8886; }
    a { color: LinkText; }
    iframe { flex: 1; width: 100%; border: 0; }
</style>
<header><a href="#index.html">На главную страницу отчёта</a></header>
<iframe id="report" title="Страница отчёта"></iframe>
<noscript>Для переходов внутри отчёта включите JavaScript в браузере.</noscript>
<script type="application/json" id="files">__REPORT_FILES__</script>
<script>
const files = JSON.parse(document.getElementById("files").textContent);
const frame = document.getElementById("report");
const virtualRoot = new URL("https://report.invalid/");
const parser = new DOMParser();
let currentPage;

// Находим ресурс по пути внутри отчёта, учитывая папку текущей страницы.
function findFile(address, base) {
    const url = new URL(address, base);
    const name = decodeURIComponent(url.pathname.slice(1));
    if (url.origin === virtualRoot.origin && Object.hasOwn(files, name)) {
        return { name, hash: decodeURIComponent(url.hash), ...files[name] };
    }
    return null;
}

// Ссылки на страницы меняют адрес внутри этого HTML, в том числе на диаграммах.
function rewriteLink(link, base) {
    const address = link.getAttribute("href") || link.getAttribute("xlink:href");
    if (!address) return;
    const page = findFile(address, base);
    if (page?.name.endsWith(".html")) {
        link.removeAttributeNS("http://www.w3.org/1999/xlink", "href");
        link.setAttribute("href", new URL("#" + encodeURIComponent(page.name + page.hash), location.href));
        link.setAttribute("target", "_parent");
    } else if (/^https?:/i.test(address)) {
        link.setAttribute("target", "_blank");
        link.setAttribute("rel", "noopener");
    }
}

function renderPage(name) {
    const base = new URL(name, virtualRoot);
    const page = parser.parseFromString(files[name].text, "text/html");
    document.title = page.title || page.querySelector("h1")?.textContent || "Отчёт по курсовой";
    for (const link of page.querySelectorAll("a")) rewriteLink(link, base);

    // Подключаем стили и скрипты из этого же файла.
    for (const link of page.querySelectorAll("link[rel=stylesheet]")) {
        const file = findFile(link.getAttribute("href"), base);
        const style = page.createElement("style");
        if (file) style.textContent = file.text;
        link.replaceWith(style);
    }
    for (const script of page.querySelectorAll("script[src]")) {
        const file = findFile(script.getAttribute("src"), base);
        script.removeAttribute("src");
        if (file) script.textContent = file.text;
    }
    for (const image of page.querySelectorAll("img[src]")) {
        const file = findFile(image.getAttribute("src"), base);
        if (file?.data) image.setAttribute("src", file.data);
        else if (file) image.setAttribute("src", "data:image/svg+xml," + encodeURIComponent(file.text));
    }

    // Помещаем SVG в страницу, чтобы ссылки в диаграммах тоже работали.
    for (const graph of page.querySelectorAll("iframe[src], object[data]")) {
        const file = findFile(graph.getAttribute("src") || graph.getAttribute("data"), base);
        if (!file?.name.endsWith(".svg")) continue;
        const svg = parser.parseFromString(file.text, "image/svg+xml").documentElement;
        for (const link of svg.querySelectorAll("a")) rewriteLink(link, new URL(file.name, virtualRoot));
        svg.style.maxWidth = "100%";
        svg.style.height = "auto";
        graph.replaceWith(page.importNode(svg, true));
    }
    frame.srcdoc = "<!doctype html>" + page.documentElement.outerHTML;
}

function showAnchor() {
    const fragment = decodeURIComponent(location.hash.slice(1)).split("#")[1];
    const page = frame.contentDocument;
    if (!page) return;
    if (fragment) {
        const target = page.getElementById(fragment) || page.getElementsByName(fragment)[0];
        target?.scrollIntoView();
    } else {
        frame.contentWindow.scrollTo(0, 0);
    }
}

function openPage() {
    const requested = decodeURIComponent(location.hash.slice(1)).split("#")[0];
    const page = Object.hasOwn(files, requested) && requested.endsWith(".html") ? requested : "index.html";
    if (page === currentPage) {
        showAnchor();
    } else {
        currentPage = page;
        renderPage(page);
    }
}

frame.addEventListener("load", showAnchor);
window.addEventListener("hashchange", openPage);
openPage();
</script>
</html>
"""


def translate_coverage_summary(html):
    labels = {
        "Coverage Report": "Сводка покрытия",
        "Filename": "Файл",
        "Function Coverage": "Функции",
        "Line Coverage": "Строки",
        "Region Coverage": "Участки кода",
        "Branch Coverage": "Ветви условий",
        "Totals": "Итого",
    }
    for english, russian in labels.items():
        html = html.replace(f">{english}<", f">{russian}<")
    return html


def pack_report(folder, coverage=False):
    if not (folder / "index.html").is_file():
        raise SystemExit(f"В каталоге {folder} нет готового отчёта")

    files = {}
    for path in sorted(folder.rglob("*")):
        if not path.is_file():
            continue
        name = path.relative_to(folder).as_posix()
        if path.suffix in {".html", ".css", ".svg", ".js"}:
            contents = path.read_text(encoding="utf-8")
            if coverage and name == "index.html":  # Переводим сводку, исходники в отчёте сохраняем как есть.
                contents = translate_coverage_summary(contents)
            files[name] = {"text": contents}
        elif path.suffix in {".png", ".gif", ".jpg", ".jpeg", ".webp"}:
            media_type = mimetypes.guess_type(path.name)[0]
            binary = base64.b64encode(path.read_bytes()).decode("ascii")
            files[name] = {"data": f"data:{media_type};base64,{binary}"}

    # Экранируем угловые скобки, чтобы страницы не закрыли элемент script с данными.
    payload = json.dumps(files, ensure_ascii=False).replace("<", r"\u003c")
    output = folder.parent / (folder.name + ".html")
    output.write_text(VIEWER.replace("__REPORT_FILES__", payload), encoding="utf-8")
    print(f"HTML-отчёт: {output}")


if __name__ == "__main__":
    arguments = argparse.ArgumentParser(description=__doc__)
    arguments.add_argument("folder", type=Path, help="Папка с готовыми страницами отчёта")
    arguments.add_argument("--coverage", action="store_true", help="Перевести сводку покрытия на русский")
    options = arguments.parse_args()
    pack_report(options.folder, options.coverage)
