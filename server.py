"""HTTP adapter only: all finance operations execute in the original C++ program."""
import json, math, re, subprocess, sys, webbrowser, hashlib
from datetime import datetime, timezone
from uuid import uuid4
from pathlib import Path
from http.server import HTTPServer, SimpleHTTPRequestHandler
from urllib.parse import urlparse, parse_qs
ROOT = Path(__file__).resolve().parent
WEB = ROOT / 'web'
NUM = r'(-?\d+(?:\.\d+)?)'
HISTORY = ROOT / 'fintrack_notifications.json'

def read_history():
    if not HISTORY.exists(): return []
    data = json.loads(HISTORY.read_text(encoding='utf-8'))
    if not isinstance(data, list): raise ValueError('Invalid notification history file.')
    return data

def save_history(data):
    temporary = HISTORY.with_suffix('.tmp')
    temporary.write_text(json.dumps(data, ensure_ascii=False, indent=2), encoding='utf-8')
    temporary.replace(HISTORY)


def executable():
    paths = [ROOT/'bin'/'Release'/'FinTrack.exe', ROOT/'bin'/'Debug'/'FinTrack.exe', ROOT/'FinTrack.exe', ROOT/'fintrack']
    found = [p for p in paths if p.is_file()]
    if not found: raise RuntimeError('Build FinTrack in Visual Studio first (Ctrl+Shift+B).')
    return max(found, key=lambda p:p.stat().st_mtime)

def month_value(value):
    if not isinstance(value,str) or not re.fullmatch(r'[0-9]{4}-(0[1-9]|1[0-2])', value): raise ValueError('Choose a valid month.')
    return value

def amount_value(value):
    try: n=float(value)
    except (ValueError,TypeError): raise ValueError('Enter a positive amount.')
    if not math.isfinite(n) or n<=0 or n>1e12: raise ValueError('Enter a positive amount up to 1 trillion.')
    return format(n,'.15g')

def text_value(value, required=False):
    if not isinstance(value,str) or len(value)>100 or any(ord(c)<32 or c=='|' for c in value) or (required and not value.strip()): raise ValueError('Use short text without pipes or line breaks.')
    return value.strip()

def revision():
    file = ROOT / 'fintrack_data.txt'
    return hashlib.sha256(file.read_bytes() if file.exists() else b'').hexdigest()

def run(month, action=None):
    month=month_value(month); commands=[month]
    if action:
        kind=action.get('action')
        if kind=='add':
            t=action.get('type')
            if t not in ('income','expense'): raise ValueError('Choose a transaction type.')
            commands += ['1' if t=='income' else '2',amount_value(action.get('amount')),text_value(action.get('category'),True),text_value(action.get('description',''))]
        elif kind=='delete':
            if action.get('revision') != revision(): raise ValueError('Transactions changed. Refresh the page before deleting.')
            number=action.get('number')
            if type(number) is not int or not 1<=number<=2147483647: raise ValueError('Invalid transaction number.')
            commands += ['9',str(number)]
        elif kind=='fixed': commands += ['5',amount_value(action.get('amount'))]
        elif kind=='strategy':
            method=action.get('method')
            if method not in ('fixed','percentage'): raise ValueError('Choose a budget method.')
            commands += ['6','1' if method=='fixed' else '2']
        else: raise ValueError('Unknown action.')
    commands += ['3','4','7','0']
    result=subprocess.run([str(executable())],input='\n'.join(commands)+'\n',capture_output=True,text=True,encoding='utf-8',errors='replace',cwd=ROOT,timeout=10)
    out=result.stdout
    if result.returncode or result.stderr or 'Data saved. Goodbye!' not in out: raise RuntimeError('C++ could not complete the request or save data.')
    if '9. Delete transaction' not in out: raise RuntimeError('Rebuild the updated main.cpp in Visual Studio first.')
    if action and action.get('action')=='delete' and 'Transaction deleted.' not in out: raise ValueError('Transaction not found. Refresh the page.')
    totals=re.search(r'Income: EGP '+NUM+r' \| Expenses: EGP '+NUM+r' \| Balance: EGP '+NUM+r'\nBudget: EGP '+NUM+r' \| Remaining: EGP '+NUM,out)
    if not totals: raise RuntimeError('Could not read the C++ dashboard output.')
    income,expenses,balance,limit,remaining=map(float,totals.groups())
    modes=re.findall(r'=== FinTrack \| '+re.escape(month)+r' \| (.*?) ===',out)
    alerts=re.findall(r'\[(ALERT|WARNING|Budget)\] ([^\r\n]+)',out)
    transaction_text=out.rsplit('Transactions for '+month+':\n',1)[1].split('\n=== FinTrack',1)[0]
    rows=[]
    for line in transaction_text.splitlines():
        m=re.fullmatch(r'(\d+) \| (Income|Expense) \| (.*?) \| (.*?) \| EGP '+NUM,line)
        if m: rows.append(dict(number=int(m[1]),type=m[2],category=m[3],description=m[4],amount=float(m[5])))
    chart_text=out.split('Spending by category (each # = about 5%):\n',1)[1].split('\n=== FinTrack',1)[0]
    chart=[]
    for line in chart_text.splitlines():
        m=re.fullmatch(r'(.*?) \| #* '+NUM+r'% \| EGP '+NUM,line)
        if m: chart.append(dict(category=m[1],percent=float(m[2]),amount=float(m[3])))
    # The first C++ Observer message is the loaded state; the last is the result.
    # Save only a new or changed warning after a successful user action.
    # Merely visiting a month or refreshing does not create a history entry.
    notification = None
    if action and len(alerts) > 1 and alerts[-1][0] in ('WARNING', 'ALERT') and alerts[-1] != alerts[0]:
        notification = dict(id=uuid4().hex, timestamp=datetime.now(timezone.utc).isoformat(),
                            month=month, level=alerts[-1][0], message=alerts[-1][1])
    history_error = None
    try:
        history = read_history()
        if notification:
            history.insert(0, notification)
            save_history(history)
    except (OSError, ValueError) as e:
        history = None
        history_error = 'Notification history could not be read or saved: ' + str(e)
    return dict(notification=notification, notifications=history, history_error=history_error, revision=revision(),month=month,income=income,expenses=expenses,balance=balance,limit=limit,remaining=remaining,method=modes[-1],alert={'level':alerts[-1][0],'message':alerts[-1][1]},transactions=rows,chart=chart)

class Handler(SimpleHTTPRequestHandler):
    def __init__(self,*args,**kwargs): super().__init__(*args,directory=str(WEB),**kwargs)
    def end_headers(self):
        self.send_header('Cache-Control', 'no-store')
        super().end_headers()
    def reply(self,data,status=200):
        body=json.dumps(data,ensure_ascii=True).encode(); self.send_response(status); self.send_header('Content-Type','application/json'); self.send_header('Content-Length',str(len(body))); self.end_headers(); self.wfile.write(body)
    def do_GET(self):
        url=urlparse(self.path)
        if url.path!='/api/state': return super().do_GET()
        try: self.reply(run(parse_qs(url.query).get('month',[''])[0]))
        except ValueError as e: self.reply({'error':str(e)},400)
        except Exception as e: self.reply({'error':str(e)},500)
    def do_POST(self):
        if self.path!='/api/action': return self.reply({'error':'Not found'},404)
        if self.headers.get('Origin') not in (None,'http://127.0.0.1:8765','http://localhost:8765'): return self.reply({'error':'Invalid origin'},403)
        try:
            if self.headers.get_content_type()!='application/json': raise ValueError('Expected JSON.')
            length=int(self.headers.get('Content-Length','0'))
            if not 0<length<=8192: raise ValueError('Invalid request size.')
            data=json.loads(self.rfile.read(length)); self.reply(run(data.get('month'),data))
        except (ValueError,AttributeError) as e: self.reply({'error':str(e)},400)
        except Exception as e: self.reply({'error':str(e)},500)

if __name__=='__main__':
    try: executable()
    except RuntimeError as e: print(e); sys.exit(1)
    with HTTPServer(('127.0.0.1',8765),Handler) as server:
        print('FinTrack is running at http://127.0.0.1:8765. Keep this window open.')
        if '--no-browser' not in sys.argv: webbrowser.open('http://127.0.0.1:8765')
        try: server.serve_forever()
        except KeyboardInterrupt: pass
