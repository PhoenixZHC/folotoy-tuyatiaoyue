const {chromium}=require('playwright');
const {pathToFileURL}=require('node:url');
const assert=require('node:assert/strict');
(async()=>{
 const browser=await chromium.launch({executablePath:process.env.CHROME||'/usr/bin/google-chrome',headless:true});
 try {
  const page=await browser.newPage({viewport:{width:960,height:880}});
  const errors=[];
  page.on('pageerror',err=>errors.push(String(err)));
  await page.goto(pathToFileURL('dist/StampFlight.html').href);
  await page.waitForFunction(()=>v.readyState>=2&&v.currentTime>1.6&&!v.seeking);
  assert(await page.evaluate(()=>v.duration>=36&&v.videoWidth===240&&v.videoHeight===320));
  for(const [t,k] of [[2,2],[2.5,0],[4.5,1]]){
    await page.evaluate(t=>{v.currentTime=t},t);
    await page.waitForFunction(k=>!v.seeking&&get('.lit')?.dataset.key===String(k),k);
  }
  await page.click('#rate');await page.click('#sound');
  await page.click('nav button:nth-child(2)');
  await page.waitForFunction(()=>!v.paused&&v.currentTime>cues[1]/1000+2.2);
  await page.click('#toggle');
  assert(await page.evaluate(()=>v.muted&&v.paused&&v.playbackRate===0.5&&v.currentTime<cues[1]/1000+3.3));
  const before=await page.evaluate(()=>v.currentTime);
  await page.keyboard.press('ArrowRight');
  await page.waitForFunction(()=>!v.seeking);
  assert(Math.abs(await page.evaluate(()=>v.currentTime)-before-1/30)<0.002);
  await page.screenshot({path:'.work/edge/desktop.png'});
  await page.click('#lang');
  assert.equal(await page.textContent('nav button:last-child'),'Landing');
  await page.click('#rate');await page.click('nav button:last-child');
  await page.waitForFunction(()=>v.currentTime>=31.3&&!v.paused&&v.playbackRate===0.25);
  await page.click('#toggle');await page.click('#rate');
  for(const [width,height] of [[320,568],[390,844],[768,1024]]){
   await page.setViewportSize({width,height});
   assert(await page.evaluate(()=>document.body.scrollWidth<=innerWidth&&
     [...document.querySelectorAll('button')].every(b=>b.scrollWidth<=b.clientWidth)));
   if(width===390)await page.screenshot({path:'.work/edge/mobile.png'});
  }
  await page.click('nav button:first-child');
  await page.waitForFunction(()=>!v.paused&&v.currentTime<2.8);
  assert.deepEqual(errors,[]);
  console.log('PASS offline stamp replay, video, left / right / release sync, speed, mute, chapters, language and mobile');
 }finally{await browser.close()}
})().catch(err=>{console.error(err);process.exitCode=1});
