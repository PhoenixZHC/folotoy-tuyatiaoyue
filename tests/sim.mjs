// PassportSim 1.0.3 WebAssembly ABI 3, standard hardware path.
import fs from 'node:fs';
import {campaign} from './campaign.mjs';
import {createHash} from 'node:crypto';
import assert from 'node:assert/strict';
const dir=process.env.RESULT||'.work/accept', fw=process.env.FW||'build';
fs.mkdirSync(dir,{recursive:true});
const read=fs.readFileSync;
const wasm=read((process.env.SIM||'.work/sim')+'/pemu_wasm.wasm');
const w=(await WebAssembly.instantiate(wasm,{})).instance.exports;
assert.equal(w.pemu_abi_version(),3);
const ram=()=>Buffer.from(w.memory.buffer);
function input(data,call){
    let ptr=w.pemu_alloc(data.length);
    ram().set(data,ptr);
    try{return call(ptr,data.length)}finally{w.pemu_free(ptr,data.length)}
}
function output(ptr){
    assert(ptr);
    let mem=ram(),data=mem.readUInt32LE(ptr),len=mem.readUInt32LE(ptr+4),err=mem.readUInt32LE(ptr+8);
    const out=Buffer.from(mem.subarray(data,data+len));
    w.pemu_result_free(ptr);
    if(err)throw Error(out.toString());
    return out;
}
const image=read(fw+'/cloudpost-full.bin'),elf=read(fw+'/cloudpost.elf');
const sha=b=>createHash('sha256').update(b).digest('hex');
const config=Buffer.from(JSON.stringify({fw:'cloudpost'}));
// Optional sector regression starts with the previous five-route block's saved progress.
let flash=image;
if(process.env.START_ROUTE&&Number(process.env.START_ROUTE)){
    const save=read('.work/sector'+process.env.START_ROUTE+'.bin');
    assert.equal(save.length,0x6000);
    flash=Buffer.from(image);save.copy(flash,0x9000);
}
const loader=input(config,(p,n)=>w.pemu_new(p,n));
for(const [kind,blob] of [[1,flash],[2,elf]])input(blob,(p,n)=>output(w.pemu_load(loader,kind,p,n)));
const device=output(w.pemu_build(loader)).readUInt32LE(0);
const time=()=>w.pemu_now_ps(device);
const cursors=new Map();
function pull(id){
    let mem=ram(),layout=w.pemu_io_layout(device),desc=layout+48+id*16;
    const u32=p=>mem.readUInt32LE(p);
    let data=u32(desc),cap=u32(desc+4),stride=u32(desc+8),control=u32(layout+8)+16*id;
    const head=Number(mem.readBigUInt64LE(control)),tail=Number(mem.readBigUInt64LE(control+8));
    let index=Math.max(cursors.get(id)||0,tail);
    cursors.set(id,head);
    let bytes=Buffer.alloc((head-index)*stride),pos=0;
    while(index<head){
        const off=index%cap,n=Math.min(cap-off,head-index);
        mem.copy(bytes,pos,data+off*stride,data+(off+n)*stride);
        index+=n;pos+=n*stride;
    }
    return bytes;
}
const stampKeys=[];
function key(id,pushed){
    if(process.env.STAMP_EDGE)stampKeys.push([Number(time())/1e9,pushed?id:0]);
    const ev=Buffer.alloc(48);
    ev.writeUInt32LE(1313424720);ev.writeUInt32LE(1,4);ev.writeUInt32LE(48,8);
    ev.writeBigInt64LE(-1n,16);ev.writeUInt32LE(id===4?1:0,24);
    ev.writeUInt32LE(id===4?0:id-1,28);ev.writeUInt32LE(+pushed,32);
    input(ev,(p,n)=>output(w.pemu_input(device,p,n)));
}
let log='',peak=0,samples=0,passed=[],frames={};
const recording=[];
let recentPeak=0;
const video=process.env.REPLAY||process.env.SHOWCASE||process.env.GUARD_VIDEO||process.env.BEETLE_VIDEO||process.env.RUSH_VIDEO||process.env.STAMP_EDGE?fs.openSync(dir+'/flight.raw','w'):null;
let frameIndex=0;
function step(ms){
    let end=time()+BigInt(ms)*1000000000n;
    do{
        let frameAt=BigInt(Math.round((frameIndex+0.42)*1e12/30));
        let until=video&&frameAt<end?frameAt:end;
        let code=w.pemu_run(device,until,25000000n);
        if(video&&time()>=frameAt){
            const mem=ram(),ptr=mem.readUInt32LE(w.pemu_io_layout(device)+16);
            fs.writeSync(video,mem,ptr,153600);frameIndex++;
        }
        if(code>1)throw Error(output(w.pemu_last_stop(device)).toString());
        const text=pull(0).toString()+pull(2).toString();
        log+=text;process.stdout.write(text);
        const audio=pull(3);samples+=audio.length/2;
        if(process.env.RECORD)recording.push(audio);
        for(let i=0;i<audio.length-1;i+=6){
            recentPeak=Math.max(recentPeak,Math.abs(audio.readInt16LE(i)));
            peak=Math.max(peak,recentPeak);
        }
    }while(time()<end);
    assert(!/Guru Meditation|abort\(\)|assert failed|Task watchdog got triggered/.test(log));
}
function tap(id,hold=86,after=96){key(id,true);step(hold);key(id,false);step(after)}
function shot(name){
    const mem=ram(),ptr=mem.readUInt32LE(w.pemu_io_layout(device)+16);
    const frame=Buffer.from(mem.subarray(ptr,ptr+153600)).swap16();
    fs.writeFileSync(dir+'/'+name+'.rgb',frame);
    assert(new Set(frame).size>20,'empty frame');
    frames[name]=sha(frame);
}
function check(page,selection,tag){
    let m=[...log.matchAll(/ui=(\d+) sel=(\d+) route=(-?\d+)/g)].at(-1);
    assert(m,'no UI logs');
    assert.equal(+m[1],page,tag);
    if(selection!=null)assert.equal(+m[2],selection,tag);
    passed.push(tag);
    if(tag)shot(tag);
}
const [up,down,ok]=[1,2,3];
let complete=false;
try{
    if(process.env.DISPLAY_LAB){
        for(let n=0;n<40&&!log.includes('BENCH bytes=');n++)step(500);
        assert(log.includes('BENCH bytes='));
        step(250);shot('final');passed.push('360 frames and audio');
    }else if(process.env.WARDROBE){
        step(1550);check(0,0,'home');
        for(let lang=0;lang<2;lang++){
            if(lang){tap(up);tap(ok);tap(up);}
            else{tap(up);tap(up);}
            tap(ok);check(8,0,'club'+lang);tap(ok);
            const heads=new Set();
            for(let slot=0;slot<5;slot++){
                for(let item=0;item<=7;item++){
                    const tag='fit'+lang+slot+item;
                    if(item)tap(down);
                    check(9,item,tag);
                    const frame=read(dir+'/'+tag+'.rgb');
                    const top=sha(frame.subarray(13*480,49*480));
                    if(!item)heads.add(top);
                    assert.equal(heads.size,slot+1);
                    assert(heads.has(top));
                    if(item>0&&item<7){
                        tap(ok);check(9,item,tag+'Locked');
                        const after=read(dir+'/'+tag+'Locked.rgb');
                        assert(frame.subarray(179*480).equals(after.subarray(179*480)),tag);
                        assert.equal(sha(after.subarray(13*480,49*480)),top);
                    }
                }
                tap(down);tap(ok);
            }
            check(8,0,'done'+lang);
            tap(ok);tap(up);tap(ok);check(8,0,'exit'+lang);
            tap(up);tap(ok);check(0,4,'back'+lang);
            tap(down);tap(down);
        }
        passed.push('80 wardrobe states, blocked selections, wrap and early exit');
    }else if(process.env.SHOWCASE){
        step(1550);check(0,0,'home');
        tap(up,95,340);check(0,5,'language');
        tap(ok,95,900);check(0,5,'english');
        tap(down,90,400);check(0,0,'routes');
        tap(ok,95,900);check(1,0,'map');
        campaign({step,ram,log,shot,check,tap,key,layout:JSON.parse(read('.work/layout.json')),passed,read,
            save:a=>fs.writeFileSync(dir+'/flights.json',JSON.stringify(a,null,2))});
        step(1250);check(7,0,'delivered');
        assert.match(log,/stars=3 tilt=0 music=1 lang=1 chain=([1-9]\d+|[6-9])\b/);
    }else if(process.env.REPLAY||process.env.FEEDBACK){
        step(1250);check(0,0,'title');
        if(process.env.FEEDBACK){
            tap(ok,125,60);check(1,0,'map');
            campaign({step,ram,log,shot,check,tap,key,layout:JSON.parse(read('.work/layout.json')),passed,read});
            tap(ok,100,500);shot('paused');step(500);shot('still');tap(ok,115,225);shot('resume');
            assert.equal(frames.paused,frames.still);
            assert.notEqual(frames.still,frames.resume);
            const pause=log.match(/ui=5 sel=0 route=0 height=(\d+) stamps=(\d+)/);
            assert(pause&&+pause[1]>=650&&+pause[2]>=4);
            check(4,0,'flyingAgain');
        }else{
            tap(ok,90,650);check(1,0,'sel2');
            campaign({step,ram,log,shot,check,tap,key,layout:JSON.parse(read('.work/layout.json')),passed,read,
                save:a=>fs.writeFileSync(dir+'/flights.json',JSON.stringify(a,null,2))});
            check(7,0,'success');
            // ADC polling can shift a collection by a frame between builds.
            const result=log.match(/ui=7 sel=0 route=0 height=(\d+) stamps=(\d+) best=0 stars=3/);
            assert.equal(JSON.parse(read(dir+'/flights.json'))[0].mark,10);
            assert(result&&+result[1]>=2850&&+result[2]>=22,'three-star basket landing');
            step(1200);check(7,0,'starsShown');
            tap(ok);check(4,0,'next');
            tap(ok);tap(down);tap(ok);check(4,0,'restarted');
            assert.equal([...log.matchAll(/ui=4 sel=0 route=1 height=0 stamps=0/g)].length,2);
        }
    }else{
    step(process.env.MOTION?3150:1550);check(0,0,'home');
    if(process.env.MOTION){
        assert(log.includes('motion recovered'));passed.push('recovered after 3 failed initial probes');
    }
    tap(ok);check(1,Math.min(59,Number(process.env.START_ROUTE||0)),'select');
    if(process.env.RESPONSE){
        const layout=JSON.parse(read('.work/layout.json'));
        let ptr=-1;
        const state=k=>ram().readInt32LE(ptr+layout[k]);
        while((ptr=ram().indexOf(Buffer.from([1,1,80,67]),ptr+1))>=0){
            if(state('page')===1&&state('route')===-1&&state('ticks')>0&&state('ticks')<300)break;
        }
        assert(ptr>0);
        tap(ok,70,60);check(4,0,'testPlay');
        const results=[];
        let held=0;
        const trials=process.env.PHASE_SWEEP?60:15;
        for(let trial=0;trial<trials;trial++){
            if(trial){
                tap(ok);tap(down);tap(ok,67,45+(trial%15)*3);
                assert.equal(state('page'),4);
            }
            const direction=trial%2?up:down;
            let delta=direction===up?-1:1;
            const sample=(id,kind)=>{
                const x0=state('x'),begin=time();
                if(held)key(held,false);
                if(id)key(id,true);
                held=id;
                let recognition,ready,edge=x0;
                for(let i=0;i<240;i+=2){
                    step(2);
                    if(state('key')===id&&recognition===undefined){
                        recognition=Number(time()-begin)/1e9;
                        edge=state('x');
                    }
                    if(recognition!==undefined&&(!id?state('vx')===0:state('vx')*delta>0)){
                        ready=Number(time()-begin)/1e9;break;
                    }
                }
                assert(ready!==undefined&&recognition<=80&&ready<=200);
                const displacement=Math.abs(state('x')-x0)/16;
                results.push({trial,kind,recognition,ready,displacement,coast:Math.abs(state('x')-edge)/16});
            };
            sample(direction,'press');step(110+(process.env.PHASE_SWEEP?(trial*7)%33:0));
            delta*=-1;sample(direction===up?down:up,'reverse');step(85+(process.env.PHASE_SWEEP?(trial*11)%29:0));
            sample(0,'release');assert.equal(state('vx'),0);
        }
        fs.writeFileSync(dir+'/response.json',JSON.stringify(results,null,2));
        passed.push(`${trials} starts, ${trials} reversals and ${trials} stops`);
    }else if(process.env.MIXER){
        const mix=()=>[...log.matchAll(/POST: mix track=(\d+) master=(\d+) bgm=(\d+) fx=(\d+)/g)].at(-1).slice(1).map(Number);
        const silence=()=>{step(290);recentPeak=0;step(350);assert.equal(recentPeak,0)};
        const audible=()=>{recentPeak=0;step(460);assert(recentPeak>250)};
        const commitCount=()=>log.split('POST: profile 0 ').length-1;
        const levels=(m,b,e)=>assert.deepEqual(mix(),[1,m,b,e]);
        tap(up);tap(ok);tap(up);tap(up);tap(up);tap(ok);check(3,0,'options');
        levels(8,7,8);audible();
        tap(down);tap(down);tap(ok);levels(8,0,8);silence();
        recentPeak=0;tap(down);assert(recentPeak>100);tap(ok);levels(8,0,0);silence();
        tap(down);check(3,4,'disabled');tap(up);tap(ok);levels(8,0,8);
        tap(up);tap(ok);levels(8,7,8);tap(down);tap(down);
        const before=commitCount();
        tap(ok);tap(down,1650);levels(0,7,8);silence();check(3,4,'zero');
        tap(up,1950);levels(10,7,8);audible();check(3,4,'max');
        for(let i=0;i<4;i++)tap(down);
        assert.equal(commitCount(),before);tap(ok);assert.equal(commitCount(),before+1);
        tap(down);tap(ok);tap(down);tap(down);tap(down);check(3,5,'music40');tap(ok);
        tap(down);tap(ok);tap(up);check(3,6,'fx90');tap(ok);
        levels(6,4,9);
        tap(down);tap(ok);check(3,7,'preview');
        tap(up);assert.equal(mix()[0],15);tap(down);
        const tracks=[];
        for(let i=1;i<=15;i++){
            if(i!==1)tap(down);
            assert.equal(mix()[0],i);audible();tracks.push(recentPeak);
            if(i===2||i===14||i===15)shot('track'+i);
        }
        tap(ok);levels(6,4,9);tap(down);tap(ok);check(0,3,'homeMix');
        tap(4,2600,500);tap(4,800,1500);check(0,0,'bootMix');levels(6,4,9);
        tap(up);tap(ok);tap(up);tap(up);tap(ok);check(3,0,'englishMix');
        for(let j=0;j<7;j++)tap(down);
        tap(ok);for(let j=0;j<9;j++)tap(down);check(3,7,'longName');
        tap(ok);levels(6,4,9);
        console.log('TRACK PEAKS',JSON.stringify(tracks));
        passed.push('separate mute, master 0 and 100, one commit per slider, preview cycle, power restore 60/40/90');
    }else if(process.env.IDLE){
        for(let i=0;i<63;i++)step(1000);
        recentPeak=0;step(300);assert.equal(recentPeak,0);
        for(let i=0;i<240;i++)step(1000);
        assert.equal(recentPeak,0);passed.push('5 minute idle');
        tap(ok);check(1,0,'wakeOnly');
        tap(ok);check(4,0,'wakePlay');
        assert(recentPeak>0);
    }else if(process.env.MOTION){
        assert(/tilt=1/.test(log));
        const o=JSON.parse(read('.work/layout.json'));
        let ptr=-1;
        const state=(k)=>ram().readInt32LE(ptr+o[k]);
        while((ptr=ram().indexOf(Buffer.from([1,1,80,67]),ptr+1))>=0){
            if(state('page')===1&&state('route')===-1&&state('ticks')>0&&state('ticks')<300)break;
        }
        assert(ptr>0);
        tap(ok,70,70);
        check(4,0,'tilt');
        assert(!ram()[ptr+o.manual]);
        // Align to each sensor phase instead of assuming a fixed flash boot duration.
        function awaitMotion(predicate,timeout){
            for(let n=0;n<timeout&&!predicate();n+=15)step(15);
            assert(predicate(),'timed out waiting for sensor response');
        }
        awaitMotion(()=>state('vx')>24,500);
        awaitMotion(()=>state('vx')<=0,380);
        const right=state('x');shot('right');
        awaitMotion(()=>state('vx')< -24,180);step(132);
        const left=state('x');shot('left');
        console.log('Axis test',right/16,left/16);
        assert(right>125*16&&left<right-64);
        awaitMotion(()=>state('page')===5,1100);step(70);check(5,0,'disconnect');
        assert(ram()[ptr+o.dropped]&&ram()[ptr+o.manual]);
        tap(ok);check(4,0,'resume');
        const before=state('x');tap(down,95,80);
        assert(state('x')>before);
        awaitMotion(()=>ram()[ptr+o.ready]===1,2500);
        assert.equal((log.match(/motion recovered/g)||[]).length,2);
        assert(ram()[ptr+o.manual]&&state('page')===4);
        passed.push('long outage, reinitialization and recovery without switching during flight');
        tap(ok);check(5,0,'pauseAfterRecovery');
        tap(down);tap(ok);check(4,0,'tiltAgain');
        assert(!ram()[ptr+o.manual]&&ram()[ptr+o.ready]);
        passed.push('automatic tilt restored on retry');
        const byte=k=>ram()[ptr+o[k]];
        assert.equal(byte('sensitivity'),2);
        // Exit without a loss, then let the lava catch the stationary courier twice.
        tap(ok);tap(up);tap(ok);check(0,0,'tiltHome');
        tap(up);tap(up);tap(ok);tap(up);tap(up);tap(ok);
        check(13,1,'tiltTrials');tap(down);tap(down);tap(ok);
        for(let loss=1;loss<=2;loss++){
            assert(!byte('manual')&&byte('ready'));
            awaitMotion(()=>state('page')===6,6000);step(480);
            check(6,0,'tiltLoss'+loss);assert.equal(byte('tilt_losses'),loss);
            tap(up);check(6,loss===1?2:3,'tiltUp'+loss);
            if(loss===1){tap(down);tap(ok);}
        }
        tap(ok);check(3,1,'tiltOptions');assert(byte('tilt_settings'));
        tap(ok);assert.equal(byte('sensitivity'),0);
        tap(ok);assert.equal(byte('sensitivity'),1);
        tap(up);tap(up);tap(ok);check(6,0,'tiltBack');
        assert(!byte('tilt_losses')&&!byte('tilt_settings'));
        tap(ok);check(4,0,'tiltRetry');
        assert.equal(state('mode'),4);assert(!byte('manual'));
        tap(4,2600,500);tap(4,800,3500);check(0,0,'tiltReboot');
        assert.equal(byte('sensitivity'),1);assert(byte('ready'));
        passed.push('two tilt losses, sensitivity shortcut, retry and saved level');
    }else if(process.env.POWER){
        campaign({step,ram,log,shot,check,tap,key,layout:JSON.parse(read('.work/layout.json')),passed,read,
            save:a=>fs.writeFileSync(dir+'/flights.json',JSON.stringify(a,null,2))});
        tap(down);tap(down);tap(ok);check(0,0,'beforePower');
        tap(up);tap(ok);check(0,5,'enBeforePower');
        tap(up);tap(ok);check(8,0,'club');
        tap(ok);tap(down);check(9,1,'wear');tap(ok);check(9,0,'scarf');
        tap(up);tap(ok);check(8,0,'backClub');
        tap(down);tap(ok);check(10,0,'album');tap(ok);
        tap(down);tap(ok);check(11,0,'board');tap(ok);
        tap(down);tap(ok);check(12,0,'awards');tap(ok);
        tap(down);tap(ok);check(13,1,'enTrials');
        tap(ok);check(14,0,'enDuel');tap(up);tap(ok);tap(up);tap(up);tap(ok);
        tap(down);tap(ok);check(0,4,'exitClub');
        tap(up);tap(ok);tap(down);tap(down);tap(ok);step(200);
        assert(log.includes('tilt=0 music=0'));shot('muted');
        tap(4,2600,500);tap(4,800,1500);check(0,0,'afterPower');
        assert.match(log.split('ui=0 sel=0').at(-1),/stars=3 tilt=0 music=0 lang=1 chain=[1-9]/);
        assert.match(log.split('ui=0 sel=0').at(-1),/total=[1-9]\d+ skin=1/);
        tap(up);tap(up);tap(ok);tap(down);tap(ok);check(10,0,'restoredAlbum');
        assert.equal(frames.restoredAlbum,frames.album);
        tap(ok);tap(up);tap(up);tap(ok);tap(down);tap(down);tap(ok);check(1,1,'unlocked');
        passed.push('NVS restored album, outfit, English, streak, 3 stars, music off and next route');
    }else if(process.env.BILINGUAL){
        tap(up);tap(ok);check(0,0,'zhHome');
        tap(up);check(0,5,'focus');
        tap(ok,550,100);check(0,5,'enHome');
        assert.equal((log.match(/lang=1/g)||[]).length,1);
        tap(up);tap(up);tap(ok);check(3,0,'enSettings');
        tap(up);tap(ok);tap(up);tap(ok);
        for(let i=0;i<13;i++){
            if(i)tap(down);
            check(2,i,'enGuide'+(i+1));
        }
        tap(ok);tap(up);tap(up);tap(ok);check(1,0,'enSelect');
        campaign({step,ram,log,shot,check,tap,key,layout:JSON.parse(read('.work/layout.json')),passed,read,
            save:a=>fs.writeFileSync(dir+'/flights.json',JSON.stringify(a,null,2))});
        step(600);check(7,0,'enWon');
        tap(down);tap(down);tap(ok);tap(down);tap(ok);tap(ok);check(5,0,'enPause');
        tap(ok);tap(up,560,1800);check(6,0,'enLost');
        tap(down);tap(ok);tap(up);tap(ok);check(0,5,'zhReturn');
        assert.match(log.trim().split('ui=0 sel=5').at(-1),/stars=3 .*lang=0 chain=[1-9]/);
        passed.push('English and Chinese round trip with shared progress');
    }else if(process.env.CAMPAIGN||process.env.ENDLESS){
        campaign({step,ram,log,shot,check,tap,key,layout:JSON.parse(read('.work/layout.json')),passed,read,
          save:a=>fs.writeFileSync(dir+'/flights.json',JSON.stringify(a,null,2))});
        if(process.env.ENDLESS)assert.equal(frames.highScore,frames.restored);
    }else{
    tap(ok,78,55);check(4,0,'play');
    tap(down,206,102);shot('jump');
    tap(ok);check(5,0,'pause');
    tap(down);tap(down);tap(ok);check(0,0,'return');
    tap(up);tap(up);tap(up);tap(ok);check(3,0,'settings');
    tap(down);tap(down);tap(ok);step(160);shot('music');
    tap(ok);tap(up);tap(up);tap(up);tap(ok);check(0,3,'back');
    tap(up);tap(ok);check(2,0,'guide');
    tap(down);check(2,1,'items');tap(down);check(2,2,'clouds');
    tap(down);check(2,3,'combo');
    for(let i=4;i<13;i++){tap(down);check(2,i,'guide'+(i+1))}

    tap(ok);tap(up);tap(ok);check(4,0,'endless');
    tap(up,560,1700);check(6,0,'after');
    assert.match(log,/route=-1 height=93 stamps=\d+ best=93/);
    tap(down);tap(ok);tap(up);tap(up);tap(ok);tap(down);tap(down);tap(ok);check(11,0,'ranked');
    tap(ok);tap(down);tap(down);tap(down);tap(ok);tap(down);tap(down);tap(down);tap(ok);
    tap(up,560,1700);check(6,0,'lostAgain');
    tap(ok);check(4,0,'retry');
    tap(ok);check(5,0,'pauseAgain');
    tap(ok);check(4,0,'resume');
    tap(ok);tap(down);tap(ok);check(4,0,'restart');
    assert.notEqual(frames.play,frames.jump);
    assert.notEqual(frames.items,frames.clouds);
    assert.notEqual(frames.settings,frames.music);
    }
    }
    assert(samples>1000&&peak>50,'silent');
    complete=true;
}finally{
    if(video)fs.closeSync(video);
    if(process.env.STAMP_EDGE)fs.writeFileSync(dir+'/keys.json',JSON.stringify(stampKeys));
    if(recording.length)fs.writeFileSync(dir+'/mono.pcm',Buffer.concat(recording));
    fs.writeFileSync(dir+'/serial.log',log);
    const summary={complete,passed,frames,ms:Number(time())/1e9,samples,peak,sha256:sha(image),flash:sha(flash),elf:sha(elf),sim:sha(wasm)};
    fs.writeFileSync(dir+'/report.json',JSON.stringify(summary,null,2));
    console.log('simulation',complete,summary.ms,samples,peak);
}
