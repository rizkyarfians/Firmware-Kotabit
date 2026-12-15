from playwright.sync_api import sync_playwright
from pathlib import Path
from urllib.parse import parse_qsl
with sync_playwright() as p:
 b=p.chromium.launch(executable_path=__import__('os').getenv('CHROMIUM'))
 page=b.new_page(viewport=dict(width=1280,height=840))
 page.on('pageerror',lambda e:print('ERROR',e))
 page.on('console',lambda m:print(m.text[:300]) if m.type=='error' else None)
 data=dict(device='kotabit-e072a1118d08',ip='192.168.4.1',adc=120,angle=90,target=90,wet=400,dry=150,inside=0,outside=90,speed=67,rules=3)
 def handle(r):
  path=r.request.url.split('?')[0].split('test/')[-1]
  if path=='':return r.fulfill(path='web/index.html')
  if path=='blockly.js':return r.fulfill(path='.pio/kotabit/blockly.js')
  if path.startswith('api/'):
   if path=='api/program':
    assert r.request.headers['x-kotabit']=='studio'
    data.update({k:int(v) for k,v in parse_qsl(r.request.post_data)})
   return r.fulfill(json=data)
  print(path);r.fulfill(status=404)
 page.route('**/*',handle)
 page.goto('http://test/');page.wait_for_function("loaded")
 assert page.evaluate("loaded")
 print(page.locator('#msg').inner_text())
 page.set_viewport_size(dict(width=390,height=844));page.wait_for_timeout(400)
 page.set_default_timeout(3000)
 page.locator('#rate').evaluate("el=>{el.value=120;el.dispatchEvent(new Event('input'))}")
 assert page.evaluate("get('speed').getFieldValue('speed')")==120
 page.locator('.mobile .save').click();page.wait_for_timeout(200)
 assert data['speed']==120
 page.reload();page.wait_for_function('loaded')
 assert page.locator('#rate').input_value()=='120'
 page.evaluate("get('wet').setFieldValue(140,'wet')")
 page.wait_for_timeout(100)
 assert 'lebih kecil' in page.locator('#msg').inner_text()
 page.evaluate("get('wet').setFieldValue(430,'wet');get('dry').dispose(true)")
 page.wait_for_timeout(200)
 page.locator('.mobile .save').click();page.wait_for_timeout(250)
 assert data['rules']&3==1 and data['wet']==430
 page.locator('[data-add=dry]').click();page.wait_for_timeout(200)
 page.locator('.mobile .save').click();page.wait_for_timeout(250)
 assert data['rules']==7
 page.reload();page.wait_for_function("loaded")
 assert page.evaluate("tail().type")=='dry'
 page.locator('.mobile .reset').click();page.wait_for_timeout(120)
 assert page.evaluate('compile().wet')==400
 print('PASS')
