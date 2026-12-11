// Presentation only. All financial operations run in main.cpp via server.py.
const $=id=>document.getElementById(id);
const money=n=>new Intl.NumberFormat('en-EG',{style:'currency',currency:'EGP',minimumFractionDigits:2}).format(n);
const now=new Date(); $('month').value=`${now.getFullYear()}-${String(now.getMonth()+1).padStart(2,'0')}`;
const palette=['#176b51','#76b59a','#d6a75d','#7397bd','#9c83bd','#b66b63','#a9ad70'];
function categories(){ $('categories').replaceChildren(...($('type').value==='income'?['Salary','Freelance','Gift','Other']:['Food','Transport','Shopping','Bills','Health','Entertainment','Other']).map(x=>{const o=document.createElement('option');o.value=x;return o;})); }
$('type').onchange=categories;categories();
function render(d){
 for(const key of ['income','expenses','balance']) $(key).textContent=money(d[key]);
 $('method').value=d.method==='Fixed'?'fixed':'percentage';
 if(d.method==='Fixed') $('fixed').value=d.limit; else $('fixed').value='';
 $('used').textContent=money(d.expenses)+' spent'; $('limit').textContent='of '+money(d.limit);
 $('remaining').textContent='Remaining budget: '+money(d.remaining);
 $('progress').style.width=(d.limit>0?Math.min(100,d.expenses/d.limit*100):d.expenses>0?100:0)+'%';
 $('progress').style.background=d.alert.level==='ALERT'?'#bd514c':d.alert.level==='WARNING'?'#d6a75d':'#176b51';
 $('alert').className=d.alert.level==='ALERT'?'exceeded':d.alert.level==='WARNING'?'warning':'';
 $('alert').textContent=d.alert.message; $('rows').replaceChildren();
 for(const item of [...d.transactions].reverse()){
  const tr=document.createElement('tr'); const desc=document.createElement('td');desc.textContent=item.description||item.category; const cat=document.createElement('small');cat.textContent=item.category;desc.append(cat);tr.append(desc);
  const type=document.createElement('td');type.textContent=item.type;tr.append(type);
  const amount=document.createElement('td');amount.className=item.type==='Income'?'positive':'negative';amount.textContent=(item.type==='Income'?'+':'−')+money(item.amount);tr.append(amount);
  const action=document.createElement('td');const del=document.createElement('button');del.type='button';del.className='delete-button';del.textContent='Delete';
  del.setAttribute('aria-label','Delete '+(item.description||item.category)+' '+money(item.amount));
  del.onclick=()=>{if(busy)return;if(confirm('Delete '+(item.description||item.category)+' ('+money(item.amount)+')? This cannot be undone.'))request({action:'delete',number:item.number,revision:d.revision});};
  action.append(del);tr.append(action);$('rows').append(tr);
 }
 if(!d.transactions.length){const tr=document.createElement('tr');const td=document.createElement('td');td.colSpan=4;td.textContent='No transactions yet.';tr.append(td);$('rows').append(tr);}
 $('chartTotal').textContent=money(d.expenses); $('legend').replaceChildren();let start=0;const segments=[];
 d.chart.forEach((x,i)=>{const color=palette[i%palette.length]; const end=Math.min(100,start+x.percent);segments.push(`${color} ${start}% ${end}%`);start=end;
 const row=document.createElement('div');row.className='legendrow';const dot=document.createElement('i');dot.style.background=color;const label=document.createElement('span');label.textContent=x.category+' · '+x.percent.toFixed(1)+'%';const amount=document.createElement('strong');amount.textContent=money(x.amount);row.append(dot,label,amount);$('legend').append(row);});
 $('donut').style.background=segments.length?`conic-gradient(${segments.join(',')}${start<100?', #e8eee9 '+start+'% 100%':''})`:'#e8eee9'; if(!segments.length)$('legend').textContent='No expenses yet.';
}
// Show a toast from the actual C++ BudgetAlert output, not a JS budget calculation.
let toastTimer;
function hideToast(){clearTimeout(toastTimer);$('budgetToast').hidden=true;}
$('toastClose').onclick=hideToast;
function updateToast(d, action){
 const current=d.notification;
 if(!action||!['WARNING','ALERT'].includes(d.alert.level)){hideToast();return;}
 if(!current)return;
 clearTimeout(toastTimer);
 $('budgetToast').classList.toggle('exceeded',current.level==='ALERT');
 $('budgetToast').hidden=false;
 $('toastTitle').textContent=current.level==='ALERT'?'Budget exceeded':'Budget warning';
 $('toastMessage').textContent=current.message;
 toastTimer=setTimeout(hideToast,8000);
}
let notificationHistory=null;
function renderHistory(){
 const list=$('notificationList');list.replaceChildren();
 const count=$('notificationCount');count.hidden=!notificationHistory?.length;count.textContent=notificationHistory?.length||0;
 if(!Array.isArray(notificationHistory)){const p=document.createElement('p');p.textContent='Notification history is unavailable.';list.append(p);return;}
 const filter=$('historyFilter').value;
 const items=notificationHistory.filter(x=>filter==='all'||x.level===filter);
 if(!items.length){const empty=document.createElement('div');empty.className='history-empty';empty.textContent=notificationHistory.length?'No notifications match this filter.':'No notifications yet. New budget warnings will appear here.';list.append(empty);return;}
 for(const item of items){
  const row=document.createElement('article');row.className='history-item'+(item.level==='ALERT'?' exceeded':'');
  const icon=document.createElement('span');icon.className='history-icon';icon.textContent='!';icon.setAttribute('aria-hidden','true');
  const body=document.createElement('div');body.className='history-body';
  const title=document.createElement('strong');title.textContent=item.level==='ALERT'?'Budget exceeded':'Budget warning';
  const msg=document.createElement('p');msg.textContent=item.message;
  const meta=document.createElement('small');meta.textContent='Budget month: '+item.month+' · '+new Date(item.timestamp).toLocaleString();
  body.append(title,msg,meta);row.append(icon,body);list.append(row);
 }
}
$('historyFilter').onchange=renderHistory;
function showView(){
 const notifications=location.hash==='#notifications';
 $('dashboardView').hidden=notifications;$('notificationsView').hidden=!notifications;
 document.querySelectorAll('aside a').forEach(a=>{
  const active=notifications?a.id==='notificationsNav':a.hash===(location.hash||'#overview');
  a.classList.toggle('active',active);if(active)a.setAttribute('aria-current','page');else a.removeAttribute('aria-current');
 });
 if(notifications){window.scrollTo(0,0);renderHistory();}
 else if(location.hash&&location.hash!=='#overview'){document.getElementById(location.hash.slice(1))?.scrollIntoView();}
 else window.scrollTo(0,0);
}
window.addEventListener('hashchange',showView);showView();
let busy=false;
async function request(action){if(busy)return;busy=true; const controls=[...document.querySelectorAll('button,input,select')];controls.forEach(x=>x.disabled=true);$('status').textContent='Connecting to C++…';$('status').className='';try{const r=action?await fetch('/api/action',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({...action,month:$('month').value})}):await fetch('/api/state?month='+encodeURIComponent($('month').value));const d=await r.json();if(!r.ok)throw new Error(d.error||'Request failed');render(d);notificationHistory=Array.isArray(d.notifications)?d.notifications:null;renderHistory();updateToast(d,action);const historyError=d.history_error||(!Object.prototype.hasOwnProperty.call(d,'notifications')?'Notification history needs the updated server.py. Stop the server, replace server.py and restart FinTrack.':'');$('status').textContent=historyError||(action?.action==='delete'?'Transaction deleted.':'');if(historyError)$('status').className='error';return true;}catch(e){$('status').textContent=e.message;$('status').className='error';return false;}finally{busy=false;controls.forEach(x=>x.disabled=false);}}
$('month').onchange=()=>request();
$('transactionForm').onsubmit=async e=>{e.preventDefault();if(await request({action:'add',type:$('type').value,amount:$('amount').value,category:$('category').value,description:$('description').value})){ $('amount').value='';$('description').value=''; }};
$('strategyForm').onsubmit=e=>{e.preventDefault();request({action:'strategy',method:$('method').value});};
$('fixedForm').onsubmit=e=>{e.preventDefault();request({action:'fixed',amount:$('fixed').value});};request();
