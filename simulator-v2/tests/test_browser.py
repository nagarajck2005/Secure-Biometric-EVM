"""Chromium integration tests for the fictional offline simulator.
Run: python -m pip install playwright; playwright install chromium; python tests/test_browser.py
Optionally set CHROMIUM_PATH to a system Chromium binary.
"""
from pathlib import Path
import os, re
from playwright.sync_api import sync_playwright, expect
ROOT=Path(__file__).resolve().parents[1]
passed=[]
with sync_playwright() as p:
    opts={'headless':True,'args':['--no-sandbox']}
    if os.environ.get('CHROMIUM_PATH'): opts['executable_path']=os.environ['CHROMIUM_PATH']
    browser=p.chromium.launch(**opts)
    page=browser.new_page(viewport={'width':1440,'height':1000},accept_downloads=True)
    errors=[]; requests=[]
    page.on('pageerror',lambda e: errors.append(str(e)))
    page.on('request',lambda r: requests.append(r.url))
    page.on('dialog',lambda d:d.accept())
    page.set_content((ROOT/'index.html').read_text())
    page.clock.install()
    def ck(name,condition):
        assert condition,name
        passed.append(name)
    def click(id):page.locator('#'+id).click()
    def txt(id):return page.locator('#'+id).text_content()
    def disabled(id):return page.locator('#'+id).is_disabled()
    def view(name):page.locator(f'[data-view="{name}"]').click()
    def select(mode):page.locator('#scenario').select_option(mode)
    def key(k):page.locator(f'[data-key="{k}"]').click()
    def enter():click('fill');key('enter')
    def scan(id):click(id);page.clock.run_for(1300)
    def ballot(c='A'):page.locator(f'[data-c="{c}"]').click()
    def vote(c='A'):ballot(c);click('confirm');page.clock.run_for(1200)
    def reset():click('reset')
    def auth():enter();scan('fp');scan('face')
    ck('initial ballot locked',disabled('confirm') and disabled('fp') and disabled('face'))
    click('test');ck('22 isolated self-checks',txt('testResult')=='22/22 Passed')
    view('count');ck('pre-close results hidden',page.locator('#countLocked').is_visible() and page.locator('#countResults').is_hidden())
    view('booth');key('1');key('0');key('0');key('1');ck('keypad entry',txt('idread')=='1001');key('clear');ck('keypad clear',txt('idread')=='----');enter();ck('ID accepted',not disabled('fp') and disabled('face'));ck('virtual buzzer pulse',txt('buzzerState')=='Buzzer: ON');page.clock.run_for(250);ck('virtual buzzer stops',txt('buzzerState')=='Buzzer: OFF')
    view('bio');click('fp');ck('fingerprint scan animation',page.locator('#fpScan').get_attribute('visibility')=='visible');page.clock.run_for(1000);ck('fingerprint match',txt('fpState')=='MATCHED' and not disabled('face'))
    click('face');ck('camera scan animation',page.locator('#faceScan').get_attribute('visibility')=='visible');view('electronics');ck('camera communication signal active','active' in page.locator('#sigCAM').get_attribute('class').split());page.clock.run_for(1200);ck('authorized ballot',txt('lcd1')=='Authorized' and page.locator('[data-c="A"]').is_enabled());view('booth');ck('booth synchronized',txt('boothBallot')=='UNLOCKED' and '120' in page.locator('#voter').get_attribute('transform'))
    ballot('A');click('confirm');view('memory');ck('journal pending',page.locator('#cells .pending').count()==8 and txt('journalState').startswith('Journal: pending'));page.clock.run_for(1100);ck('single recorded ballot',txt('recorded')=='1' and txt('lcd1')=='VOTE RECORDED');ck('privacy log has no voter/choice mapping',not re.search(r'100[1-9]|Candidate [ABC]|NOTA',txt('log')))
    click('next');select('duplicate');enter();scan('fp');ck('duplicate denied',txt('lcd2')=='Duplicate voter' and txt('recorded')=='1' and disabled('confirm'))
    for mode,reason,stage in [('invalid','Invalid ID','id'),('fpMismatch','Fingerprint mismatch','fp'),('sensorFault','Fingerprint sensor unavailable','fp'),('faceMismatch','Face mismatch','face'),('cameraFault','Camera unavailable','face'),('timeout','Communication timeout','face')]:
        click('next');select(mode);enter()
        if stage!='id':scan('fp')
        if stage=='face':scan('face')
        ck(mode+' blocked',txt('lcd2')==reason and disabled('confirm') and txt('recorded')=='1')
    click('next');select('storageFault');auth();vote();ck('storage failure no ballot',txt('lcd2')=='Storage failure' and txt('recorded')=='1')
    click('next');select('cancelCase');auth();ballot('C');click('cancel');ck('cancel no ballot',txt('lcd2')=='NO VOTE RECORDED' and txt('recorded')=='1')
    click('next');select('interrupt');auth();vote('B');ck('power interruption pending',txt('power')=='OFF' and txt('recorded')=='1' and disabled('confirm') and txt('buzzerState')=='Buzzer: OFF');view('memory');ck('journal visible after virtual interruption',page.locator('#cells .pending').count()==8);click('restore');ck('recovery exactly once',txt('recorded')=='2' and txt('journalState')=='Journal: recovered successfully' and disabled('restore'));click('cut');click('restore');ck('second restart no recount',txt('recorded')=='2')
    click('register');ck('fictional registration',txt('registered')=='5' and txt('idread')=='1005');select('normal');enter();click('fp');click('cut');page.clock.run_for(2000);click('restore');ck('stale scan cancelled on power interruption',txt('lcd1')=='WELCOME' and txt('recorded')=='2')
    click('close');ck('close unlocks aggregate counts only',txt('election')=='CLOSED' and page.locator('#countResults').is_visible() and 'Tie at highest total: A, B' in txt('countResults'));ck('closed ballot and registration disabled',disabled('register') and disabled('confirm') and disabled('fill'))
    for code,title in [('hi','सुरक्षित बायोमेट्रिक ईवीएम'),('kn','ಸುರಕ್ಷಿತ ಬಯೋಮೆಟ್ರಿಕ್ ಇವಿಎಂ'),('en','Secure Biometric EVM')]:
        page.locator('#language').select_option(code);ck('language '+code,page.locator('h1').inner_text()==title and page.locator('html').get_attribute('lang')==code and page.locator('#countResults').is_visible());page.set_viewport_size({'width':375,'height':812});ck('localized mobile '+code,page.evaluate('document.documentElement.scrollWidth <= innerWidth'));page.set_viewport_size({'width':1440,'height':1000})
    click('audio');ck('sound toggle on',page.locator('#audio').get_attribute('aria-pressed')=='true');click('audio');ck('sound toggle off',page.locator('#audio').get_attribute('aria-pressed')=='false')
    click('full');page.clock.run_for(100);ck('fullscreen entered',page.evaluate('!!document.fullscreenElement'));click('full');page.clock.run_for(100);ck('fullscreen exited',not page.evaluate('!!document.fullscreenElement'))
    reset();ck('reset restores state',txt('recorded')=='0' and txt('registered')=='4' and txt('election')=='OPEN');click('close');ck('empty count correct','No mock ballots cast.' in txt('countResults'));reset()
    click('auto');page.clock.run_for(19000);ck('automatic demo completes',txt('recorded')=='2' and txt('election')=='CLOSED' and 'Automatic demonstration complete.' in txt('log'));reset();click('auto');click('auto');page.clock.run_for(5000);ck('automatic stop prevents further steps',txt('recorded')=='0' and txt('election')=='OPEN')
    reset();view('booth');page.screenshot(path=str(ROOT/'desktop-preview.png'),full_page=True)
    for width in [375,320]:
        page.set_viewport_size({'width':width,'height':812});ck('responsive '+str(width),page.evaluate('document.documentElement.scrollWidth <= innerWidth'));view('memory');ck('memory responsive '+str(width),page.evaluate('document.documentElement.scrollWidth <= innerWidth'));view('booth')
    page.set_viewport_size({'width':375,'height':812});page.screenshot(path=str(ROOT/'mobile-preview.png'),full_page=True)
    ck('no runtime JavaScript errors',not errors);ck('no network requests',not requests);ck('no local/session storage',not re.search(r'\b(?:localStorage|sessionStorage|indexedDB|document\.cookie)\b', (ROOT/'index.html').read_text()))
    browser.close()
for name in passed: print('PASS',name)
print(f'{len(passed)}/{len(passed)} browser checks passed.')
