import json, sys, urllib.request
URL='http://127.0.0.1:8000/mcp'
def post(body, sid=None):
    h={'Content-Type':'application/json','Accept':'application/json, text/event-stream'}
    if sid: h['Mcp-Session-Id']=sid
    r=urllib.request.urlopen(urllib.request.Request(URL, json.dumps(body).encode(), h), timeout=600)
    sid=r.headers.get('Mcp-Session-Id') or sid
    raw=r.read().decode('utf-8','replace')
    if raw.startswith('event') or 'data:' in raw[:20]:
        raw='\n'.join(l[5:] for l in raw.splitlines() if l.startswith('data:'))
    return (json.loads(raw) if raw.strip() else None), sid
_, sid = post({'jsonrpc':'2.0','id':1,'method':'initialize','params':{'protocolVersion':'2025-03-26','capabilities':{},'clientInfo':{'name':'cli','version':'1'}}})
post({'jsonrpc':'2.0','method':'notifications/initialized'}, sid)
def call(toolset, tool, args=None):
    res,_=post({'jsonrpc':'2.0','id':2,'method':'tools/call','params':{'name':'call_tool','arguments':{'toolset_name':toolset,'tool_name':tool,'arguments':args or {}}}}, sid)
    return res
def py(code):
    return call('editor_toolset.toolsets.python_scripting.PythonScriptingTools','execute_python',{'script':{'language':'Python','content':code}})
if __name__=='__main__':
    mode=sys.argv[1]
    if mode=='py':
        out=py(open(sys.argv[2],encoding='utf-8').read())
    else:
        out=call(sys.argv[2], sys.argv[3], json.loads(sys.argv[4]) if len(sys.argv)>4 else {})
    s=json.dumps(out, ensure_ascii=False)
    print(s[:3000])

def save_images(res, path):
    import base64
    n=0
    for c in (res or {}).get('result',{}).get('content',[]):
        if c.get('type')=='image':
            open(path,'wb').write(base64.b64decode(c['data'])); n+=1
    return n
