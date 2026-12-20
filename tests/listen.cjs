const {chromium}=require('playwright');
const {pathToFileURL}=require('node:url');
const assert=require('node:assert/strict');
(async()=>{
 const browser=await chromium.launch({executablePath:process.env.CHROME||'/usr/bin/google-chrome',headless:true});
 try{
    const page=await browser.newPage({viewport:{width:940,height:970}});
    const errors=[];
    page.on('pageerror',e=>errors.push(String(e)));
    await page.goto(pathToFileURL('dist/Music.html').href);
    assert.equal(await page.locator('#list button').count(),15);
    assert.equal(await page.locator('#pads button').count(),29);
    const decoded=await page.evaluate(async()=>{
        const context=new OfflineAudioContext(1,1,16000);
        const clips=[];
        for(const [mime,items] of [['mpeg',tracks],['wav',pads]]){
            for(const [,title,duration,src] of items){
                const response=await fetch('data:audio/'+mime+';base64,'+src);
                const data=await context.decodeAudioData(await response.arrayBuffer());
                if(Math.abs(data.duration-duration)>.12||data.numberOfChannels!==1||
                    !data.getChannelData(0).some(x=>Math.abs(x)>.003))throw Error(title);
                clips.push(title);
            }
        }
        return clips;
    });
    assert.equal(new Set(decoded).size,44);
    await page.click('#toggle');
    await page.waitForFunction(()=>player.currentTime>0);
    await page.click('#prev');
    await page.waitForFunction(()=>index===14&&player.currentTime>0);
    await page.click('#next');await page.click('#list button:nth-child(2)');
    await page.waitForFunction(()=>index===1&&player.currentTime>0);
    await page.click('#pads button:nth-child(7)');
    await page.waitForFunction(()=>!fx.paused&&fx.currentTime>0);
    await page.screenshot({path:'.work/music.png',fullPage:true});
    await page.click('#toggle');await page.waitForFunction(()=>player.paused);
    await page.click('#lang');
    assert.equal(await page.locator('h2').textContent(),'Dawn Harbor');
    await page.setViewportSize({width:340,height:690});
    await page.screenshot({path:'.work/music-mobile.png',fullPage:true});
    assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth));
    await page.locator('#volume').fill('0');
    assert(await page.evaluate(()=>player.volume===0&&fx.volume===0));
    await page.locator('#volume').fill('75');
    assert(await page.evaluate(()=>player.volume===.75&&fx.volume===.75));
    await page.locator('#seek').fill('8');
    await page.waitForFunction(()=>Math.abs(player.currentTime-8)<.2);
    await page.click('#toggle');
    await page.evaluate(()=>{player.currentTime=player.duration-.1});
    await page.waitForFunction(()=>index===2&&player.currentTime>0&&!player.paused);
    assert.deepEqual(errors,[]);
    console.log('PASS browser decoded 44 mono assets, checked duration and signal, seek, volume, mute and automatic advance');
    console.log('PASS music room, 15 tracks, 29 cues, transport, playback, simultaneous effects, English and mobile');
 }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
