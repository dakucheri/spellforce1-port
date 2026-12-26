import sys, re, html, urllib.request

UA = {"User-Agent": "Mozilla/5.0"}

def resolve(href):
    """Разворачивает редирект-ссылки (yandex /go/v1/...) в настоящий URL."""
    if "/go/v1/" not in href:
        return href
    try:
        req = urllib.request.Request(href, headers=UA, method="HEAD")
        return urllib.request.urlopen(req, timeout=10).geturl()
    except Exception:
        # некоторые редиректы не отвечают на HEAD — пробуем GET
        try:
            req = urllib.request.Request(href, headers=UA)
            return urllib.request.urlopen(req, timeout=10).geturl()
        except Exception:
            return href

def search(query, n=5):
    from ddgs import DDGS
    for backend in ("yandex", "bing", "duckduckgo", "moea"):
        try:
            with DDGS() as d:
                results = d.text(query, max_results=n, backend=backend, region="ru-ru")
            if results:
                print(f"[источник: {backend}]\n")
                for r in results:
                    print(r["title"])
                    print(resolve(r["href"]))
                    print(r["body"][:300])
                    print("-" * 60)
                return
        except Exception as e:
            print(f"[{backend} не сработал: {e.__class__.__name__}]")
    print("Все поисковики недоступны")

def fetch(url, limit=3000):
    for target in (url, "https://r.jina.ai/" + url):
        try:
            req = urllib.request.Request(target, headers=UA)
            text = urllib.request.urlopen(req, timeout=15).read().decode("utf-8", "ignore")
            text = re.sub(r"<script.*?</script>|<style.*?</style>", "", text, flags=re.S)
            text = re.sub(r"<[^>]+>", " ", text)
            text = html.unescape(re.sub(r"\s+", " ", text))
            print(text[:limit])
            return
        except Exception as e:
            print(f"[fetch не сработал: {e.__class__.__name__}]")
    print("Страница недоступна")

if __name__ == "__main__":
    cmd = sys.argv[1]
    if cmd == "search":
        search(" ".join(sys.argv[2:]))
    elif cmd == "fetch":
        fetch(sys.argv[2])
