"""ROTA browser acceptance automation (Python Playwright + Chromium).
Install test tools separately: pip install playwright; python -m playwright install chromium
Run from repository root: python test/web-test/test_browser.py
Optional environment variable CHROMIUM_PATH selects an installed Chromium executable.
The web application itself has no dependencies.
"""
import csv
import io
import functools
import http.server
import threading
import os
import pathlib
import unittest
from playwright.sync_api import sync_playwright, expect

ROOT = pathlib.Path(__file__).resolve().parents[2]
FIXTURES = ROOT / 'test/cpp-test'
EXPECTED = ROOT / 'original-PRIMOS/output'


class BrowserTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        # Serve static assets locally, as on a deployed website.
        handler = functools.partial(http.server.SimpleHTTPRequestHandler, directory=str(ROOT / 'web'))
        cls.server = http.server.ThreadingHTTPServer(('127.0.0.1', 0), handler)
        cls.thread = threading.Thread(target=cls.server.serve_forever, daemon=True)
        cls.thread.start()
        cls.app = f'http://127.0.0.1:{cls.server.server_port}/index.html'
        cls.playwright = sync_playwright().start()
        options = {'headless': True}
        if os.environ.get('CHROMIUM_PATH'):
            options['executable_path'] = os.environ['CHROMIUM_PATH']
        cls.browser = cls.playwright.chromium.launch(**options)

    @classmethod
    def tearDownClass(cls):
        cls.browser.close()
        cls.playwright.stop()
        cls.server.shutdown()
        cls.server.server_close()
        cls.thread.join()

    def setUp(self):
        self.context = self.browser.new_context(accept_downloads=True, viewport={'width': 1280, 'height': 900})
        self.addCleanup(self.context.close)
        self.page = self.context.new_page()
        self.errors = []
        self.page.on('pageerror', lambda error: self.errors.append(str(error)))
        self.page.goto(self.app)
        self.page.on('dialog', lambda dialog: dialog.accept())

    def tearDown(self):
        self.assertEqual(self.errors, [])

    def load(self, filename):
        self.page.locator('#load-config').set_input_files(str(FIXTURES / filename))
        expect(self.page.locator('#load-status')).to_contain_text('Loaded ' + filename)

    def generate(self):
        self.page.locator('#generate').click()
        expect(self.page.locator('#report')).to_be_visible()

    def download(self, button, filename):
        with self.page.expect_download() as info:
            self.page.locator(button).click()
        self.assertEqual(info.value.suggested_filename, filename)
        return info.value.path().read_bytes()

    def check_historical(self, name):
        self.load(name + '.tsv')
        self.generate()
        expect(self.page.locator('#report-status')).to_have_text('55 dated rows; 176 staff assignments.')
        data = self.download('#download-csv', 'rota.csv').decode('utf-8')
        actual = list(csv.DictReader(io.StringIO(data)))
        self.assertTrue(all(not row.pop('status') for row in actual))
        with (EXPECTED / (name + '_expected.csv')).open(encoding='utf-8', newline='') as source:
            self.assertEqual(actual, list(csv.DictReader(source)))
        text = self.download('#download-text', 'rota.txt').decode('utf-8')
        self.assertEqual(sum(line[:4].isdigit() for line in text.splitlines()), 55)
        self.assertEqual(self.page.locator('#report tbody tr').count(), 55)

    def test_summer_and_spring(self):
        self.check_historical('summer_1987')
        self.check_historical('spring_1988')

    def test_site_maintenance_and_rotation(self):
        self.load('summer_1987.tsv')
        self.generate()
        self.page.get_by_label('Site 5 name', exact=True).fill('Gaskell')
        expect(self.page.locator('#report')).to_be_hidden()
        self.page.locator('.site').nth(4).get_by_role('button', name='Move up').click()
        self.generate()
        expect(self.page.locator('#report thead')).to_contain_text('Gaskell_PM')
        self.assertEqual(self.page.locator('#report thead th').all_text_contents()[6], 'Gaskell_PM')
        self.page.locator('#add-site').click()
        self.page.get_by_label('Site 6 name', exact=True).fill('Quebec')
        self.generate()
        expect(self.page.locator('#report thead')).not_to_contain_text('Quebec_AM')
        self.page.get_by_label('Site 6 MON AM', exact=True).select_option('2')
        self.generate()
        expect(self.page.locator('#report-status')).to_contain_text('187 staff assignments')
        expect(self.page.locator('#report tbody tr').first).to_contain_text('MASOOD')
        self.page.locator('.site').nth(5).get_by_role('button', name='Delete site').click()
        self.page.locator('#rotation').fill('2')
        self.generate()
        expect(self.page.locator('#message')).to_contain_text('Rotation does not visit every staff position')
        expect(self.page.locator('#report-status')).to_contain_text('176 staff assignments')

    def test_save_reload_and_failed_import(self):
        self.load('summer_1987.tsv')
        self.page.locator('#rotation').fill('1')
        self.generate()
        saved = self.download('#save-config', 'rota.tsv')
        self.assertIn(b'rotation\t1\n', saved)
        self.page.locator('#load-config').set_input_files({'name': 'bad.tsv', 'mimeType': 'text/plain', 'buffer': b'bad'})
        expect(self.page.locator('#message')).to_contain_text('Previous configuration retained')
        expect(self.page.locator('#report')).to_be_visible()
        self.load('spring_1988.tsv')
        expect(self.page.locator('#report')).to_be_hidden()
        self.page.locator('#load-config').set_input_files({'name': 'saved.tsv', 'mimeType': 'text/plain', 'buffer': saved})
        expect(self.page.locator('#load-status')).to_contain_text('Loaded saved.tsv')
        expect(self.page.locator('#rotation')).to_have_value('1')
        self.generate()
        expect(self.page.locator('#report-status')).to_contain_text('176 staff assignments')

    def test_new_configuration_and_validation(self):
        self.page.locator('#generate').click()
        expect(self.page.locator('#message')).to_contain_text('Title must not be blank')
        self.page.locator('#title').fill('Test rota')
        self.page.locator('#start').fill('2027-01-04')
        self.page.locator('#end').fill('2027-01-04')
        self.page.locator('#staff').fill('Alice')
        expect(self.page.locator('#rotation')).to_have_value('0')
        self.page.locator('#staff').fill('Alice\nBob')
        expect(self.page.locator('#rotation')).to_have_value('1')
        self.page.locator('#add-site').click()
        self.page.get_by_label('Site 1 name', exact=True).fill('Office')
        self.page.get_by_label('Site 1 MON AM', exact=True).select_option('1')
        self.page.get_by_label('Site 1 MON PM', exact=True).select_option('2')
        self.generate()
        expect(self.page.locator('#report-status')).to_contain_text('2 staff assignments')
        expect(self.page.locator('.site').get_by_role('button', name='Delete site')).to_be_disabled()
        self.page.locator('#add-site').click()
        self.page.get_by_label('Site 2 name', exact=True).fill('Branch')
        self.page.get_by_label('Site 2 MON AM', exact=True).select_option('1')
        self.page.locator('#generate').click()
        expect(self.page.locator('#message')).to_contain_text('Conflicting assignment')
        expect(self.page.locator('#report')).to_be_hidden()
        self.page.get_by_label('Site 2 MON AM', exact=True).select_option('0')
        self.page.locator('#staff').fill('Alice')
        self.page.locator('#generate').click()
        expect(self.page.locator('#message')).to_contain_text('Invalid staff position')

    def test_mobile_and_print(self):
        self.page.set_viewport_size({'width': 390, 'height': 844})
        self.page.locator('#sample-config').click()
        self.generate()
        self.assertTrue(self.page.evaluate('document.documentElement.scrollWidth <= window.innerWidth'))
        self.page.emulate_media(media='print')
        expect(self.page.locator('#report')).to_be_visible()
        expect(self.page.locator('#configuration-heading')).to_be_hidden()
        expect(self.page.locator('.page-header')).to_be_hidden()
        self.page.emulate_media(media='screen')
        # Test that the print button invokes the browser print interface.
        self.page.evaluate('window.print = () => { window.printInvoked = true; }')
        self.page.locator('#print-report').click()
        self.assertTrue(self.page.evaluate('window.printInvoked'))


if __name__ == '__main__':
    unittest.main(verbosity=2)
