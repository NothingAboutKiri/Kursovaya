import os
import sys
import time

from playwright.sync_api import sync_playwright

BOARD_URL = os.environ.get("BOARD_URL", "http://board-web:8080").rstrip("/")
POLL_INTERVAL = float(os.environ.get("POLL_INTERVAL", "5"))
VIEW_MS = int(os.environ.get("VIEW_MS", "1500"))
API_TOKEN = os.environ.get("MOD_BOT_TOKEN", "")


def log(message):
    print(f"[mod-bot] {message}", flush=True)


def auth_headers():
    return {"Authorization": f"Bearer {API_TOKEN}"}


class Patrol:
    def __init__(self, ctx):
        self.ctx = ctx
        self.observers = []

    def subscribe(self, observer):
        self.observers.append(observer)

    def notify(self, thread_ref):
        for observer in self.observers:
            observer(thread_ref)

    def run_once(self):
        response = self.ctx.request.get(f"{BOARD_URL}/api/moderation/pending", headers=auth_headers(), timeout=5000)
        if not response.ok:
            log(f"API /pending вернул HTTP {response.status}")
            return
        thread_refs = sorted(set(response.json()))
        if not thread_refs:
            log("тредов на модерацию нет")
            return
        log(f"на модерации треды: {thread_refs}")
        for thread_ref in thread_refs:
            self.notify(thread_ref)


class Sanitizer:
    def __init__(self, ctx):
        self.ctx = ctx

    def __call__(self, thread_ref):
        response = self.ctx.request.post(f"{BOARD_URL}/api/moderation/sanitize?ref={thread_ref}", headers=auth_headers(), timeout=5000)
        if not response.ok:
            return
        removed = response.json().get("removed", 0)
        if removed:
            log(f"тред {thread_ref}: вычищено слов — {removed}")


class Viewer:
    def __init__(self, page):
        self.page = page

    def __call__(self, thread_ref):
        self.page.goto(f"{BOARD_URL}/thread?ref={thread_ref}", wait_until="load", timeout=10000)
        self.page.wait_for_timeout(VIEW_MS)


def wait_for_board(ctx):
    for _ in range(60):
        try:
            if ctx.request.get(f"{BOARD_URL}/", timeout=3000).ok:
                log(f"доска доступна: {BOARD_URL}")
                return
        except Exception:
            pass
        time.sleep(1)
    log("доска не поднялась")
    sys.exit(1)


def login(ctx, page):
    page.goto(f"{BOARD_URL}/login", wait_until="load", timeout=10000)
    page.fill('input[name="login"]', os.environ.get("MOD_USERNAME", "moderator"))
    page.fill('input[name="password"]', os.environ["MOD_PASSWORD"])
    page.click("button")
    page.wait_for_load_state("load")
    log(f"вход модератора; cookie: {sorted(c['name'] for c in ctx.cookies())}")


def main():
    with sync_playwright() as pw:
        browser = pw.chromium.launch(args=["--no-sandbox"])
        ctx = browser.new_context()
        ctx.on("request", lambda r: log(f"запрос наружу: {r.url}") if BOARD_URL not in r.url else None)
        page = ctx.new_page()
        page.on("pageerror", lambda e: log(f"JS-ошибка: {e}"))
        wait_for_board(ctx)
        login(ctx, page)
        patrol = Patrol(ctx)
        patrol.subscribe(Sanitizer(ctx))
        patrol.subscribe(Viewer(page))
        while True:
            try:
                patrol.run_once()
            except Exception as error:
                log(f"ошибка обхода: {error!r}")
            time.sleep(POLL_INTERVAL)


if __name__ == "__main__":
    main()
