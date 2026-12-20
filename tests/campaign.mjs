// Read-only state observation. Only button edges are sent to the simulated device.
import assert from "node:assert/strict";
export function campaign({step,ram,log,shot,check,tap,key,layout:o,passed,read,save}){
    const marker=Buffer.from([1,1,80,67]);
    const mem=ram();
    let addr=-1;
    while((addr=mem.indexOf(marker,addr+1))>=0){
        if(mem.readInt32LE(addr+o.page)===1 && mem.readInt32LE(addr+o.route)===-1 &&
           mem.readInt32LE(addr+o.ticks)>0 && mem.readInt32LE(addr+o.ticks)<1800)break;
    }
    if(addr<0)throw Error("No active game in simulation");
    let view=ram(),button=0;
    const value=name=>view.readInt32LE(addr+o[name]);
    const set=k=>{
        if(k===button)return;
        if(button)key(button,false);
        if(k)key(k,true);
        button=k;
    };
    const dist=(a,b)=>((a-b+600)%240)-120;
    function decide(){
        // Optional replay: wait for a later opening, or steer off a guard's marked lane.
        if(process.env.OPENING&&value("age")<Number(process.env.OPENING))return 0;
        let y=value("y")+value("flying")*90,v=value("flying")?90:value("vy");
        if(value('rocket')){y=value('y')+value('rocket')*112;v=112}
        if(value('rotor')){y=value('y')+value('rotor')*46;v=46}
        let z=value('zone'),g=value('goal')&&value('goal')-value('high')<320?3:
            z===5||(z===11&&Math.floor(value('high')/320)%2)?2:3;
        for(;v>0;){v-=g;y+=Math.max(v,0)}
        let high=-9999,x=0,danger=null;
        for(let k=0;k<o.slots;k++){
            const pos=addr+o.pads+k*o.p.size;
            if(!view[pos+o.p.active])continue;
            if((retries||process.env.SAFE)&&view.readInt32LE(pos+o.p.item)===4&&!value("shield")){
                const dy=view.readInt32LE(pos+o.p.y)+5-value('y')/16;
                const ty=value('vy')>0?dy:-dy;
                if(ty>=-17&&ty<32+(retries%4)*10){
                    let phase=(view.readInt32LE(pos+o.p.phase)+(value('world')+6)*2)&127;
                    let storm=view.readInt32LE(pos+o.p.x)+(phase<64?phase:128-phase)-32;
                    danger=dist(storm,(value('x')+value('vx')*4)/16);
                }
            }
            if(retries&&view.readInt32LE(pos+o.p.foe)&&!value('shield')){
                const dy=view.readInt32LE(pos+o.p.foe_y)-14-value('y')/16;
                if(Math.abs(dy)<26+retries%4*5)danger=dist(view.readInt32LE(pos+o.p.foe_x),(value('x')+value('vx')*4)/16);
            }
            if(view.readInt32LE(pos+o.p.id)<0||view.readInt32LE(pos+o.p.timer)<0||view.readInt32LE(pos+o.p.type)===3)continue;
            let h=view.readInt32LE(pos+o.p.y);
            if(h*16>y||h<=high)continue;
            high=h;x=view.readInt32LE(pos+o.p.x);
        }
        if(process.env.BEETLES&&value('stomps')<2){
            for(let k=0;k<o.slots;k++){
                const pos=addr+o.pads+k*o.p.size;
                if(!view[pos+o.p.active]||view.readInt32LE(pos+o.p.type)!==o.shell)continue;
                const h=view.readInt32LE(pos+o.p.y);
                if(h*16<=y&&h*16>=value('y')-157*16&&value('high')<h+157&&
                   (value('vy')>=0||h*16<=value('y')+8*16)){
                    x=view.readInt32LE(pos+o.p.x);
                    // On route 11 go around the lift and cut back under it.
                    if(level===10&&!value('stomps')&&(value('vy')>=0||value('y')>355*16))x=192;
                    break;
                }
            }
        }
        if(process.env.BRANCH){
            for(let k=0;k<o.slots;k++){
                const pos=addr+o.pads+k*o.p.size;
                if(!view[pos+o.p.active])continue;
                let type=view.readInt32LE(pos+o.p.type),item=view.readInt32LE(pos+o.p.item);
                let h=view.readInt32LE(pos+o.p.y);
                if((type===9||item===5)&&h*16<=y+(item===5?86:0)*16&&h*16>=value('y')-1450&&value('high')<h+120){
                    x=view.readInt32LE(pos+o.p.x);break;
                }
            }
        }
        const lead=process.env.GUARD_VIDEO?3:process.env.REVISIT?[1,2,5,3,4,2][retries%6]:4;
        if(process.env.STAMP_EDGE)x+=24;
        let dx=dist(x,(value('x')+value('vx')*lead)/16);
        if(danger!=null&&Math.abs(danger)<26+(retries%5)*4){
            if(retries&&retries%5===0)return 0;
            return danger>=0?1:2;
        }
        if(Number(process.env.DODGE)>0&&value('boss')&&value('phase')>=Number(process.env.DODGE)&&value('phase')<92){
            const from=dist((value('x')+value('vx')*2)/16,value('aim'));
            const offset=from>60?from-120:from< -60?from+120:from;
            if(Math.abs(offset)<24)return offset>0?2:1;
        }
        const margin=process.env.GUARD_VIDEO?4:process.env.REVISIT?[2,3,6,4,7,4][retries%6]:5;
        return dx>margin?2:dx< -margin?1:0;
    }
    const attempts=[],seen=new Set();
    const count=Number(process.env.LEVELS||60);
    let level=Number(process.env.START_ROUTE||0),retries=0,shown=0;
    function evade(){
        let x=value("boss.x");
        // Guardian 11 advances twice as fast after locking the target.
        const dodgeAt=value("zone")===10?36:51;
        if(value("phase")>=dodgeAt&&value("phase")<105)
            x=value("aim")+(value("zone")===7&&value("boss.round")%2?40:-40);
        const dx=dist(x,(value("x")+value("vx")*3)/16);
        set(dx>5?2:dx< -5?1:0);
    }
    if(process.env.FEEDBACK){
        for(const item of read('tests/feedback.txt','utf8').trim().split(/\s+/)){
            if(item.startsWith('@')){shot(item.slice(1));continue;}
            const [id,held]=item.split('/').map(Number);
            if(held)tap(id,held,60);else step(id);
        }
        view=ram();
        const initial=value('jumps');
        let spent=0;
        for(let i=0;i<25&&!spent;i++){
            step(16);view=ram();
            for(let k=0;k<o.slots;k++){
                const p=addr+o.pads+k*o.p.size;
                if(view[p+o.p.active]&&view.readInt32LE(p+o.p.type)===3&&view.readInt32LE(p+o.p.timer)>0)spent=p;
            }
        }
        assert(spent&&value('jumps')===initial+1&&value('vy')>0);
        const height=value('y'),padId=view.readInt32LE(spent+o.p.id);
        step(45);shot('break');step(105);view=ram();shot('fall');
        // The same slot can already be serving a new platform above the camera.
        assert(!view[spent+o.p.active]||view.readInt32LE(spent+o.p.id)!==padId);
        assert(value('vy')>0&&value('y')>height&&value('jumps')===initial+1);
        passed.push('one rebound before pink ledge fractures');
        for(const item of ['rescue','seam','pre','compressed','wind','flare']){
            for(let i=0;i<6;i++){set(decide());step(49);view=ram();}
            shot(item);
        }
        for(let i=0;i<350&&value('page')===4&&value('high')<800;i++){
            set(decide());step(49);view=ram();
        }
        set(0);step(95);
        return;
    }
    if(process.env.DUELS){
        tap(2);tap(3);tap(1);tap(1);tap(3);tap(1);tap(1);tap(3);
        const cases=[],start=Number(process.env.DUELS)-1;
        for(let z=start;z<start+4;z++){
            check(13,1,'pick'+z);tap(3);
            for(let j=0;j<z;j++)tap(2);
            tap(3);view=ram();
            assert.equal(value("zone"),z);assert.equal(value("mode"),2);
            for(let i=0;i<40&&value("page")===4;i++){step(500);view=ram()}
            step(510);check(6,0,'neutral'+z);view=ram();
            assert.equal(value("cleared"),0);assert.equal(value("hits"),2);
            let idle=value("elapsed");
            tap(3,60,44);set(z%2?1:2);view=ram();
            for(let i=0;i<72&&value("page")===4;i++){step(320);view=ram()}
            // A held direction can keep dodging indefinitely, but never reloads.
            const held=value("elapsed"),alive=value("page")===4;
            assert.equal(value("cleared"),0);assert(value('shots')<=1);
            assert.equal(view.readUInt32LE(addr+o.records+4+4*z),0);
            check(alive?4:6,0,'held'+z);
            set(0);step(540);view=ram();
            if(value('page')===4){tap(3);tap(2)}
            tap(3);view=ram();
            assert.equal(value("zone"),z);assert.equal(value("mode"),2);
            for(let i=0;i<1000&&value("page")===4;i++){
                evade();step(49);view=ram();
            }
            set(0);step(800);check(7,0,'active'+z);view=ram();
            assert.equal(value("cleared"),1);assert.equal(value("stamps"),3);
            assert.equal(view.readUInt32LE(addr+o.records+4+4*z),value("elapsed"));
            cases.push({zone:z+1,idle,held,active:value("elapsed"),hits:value("hits"),shots:value("shots")});
            save(cases);console.log("DUEL",JSON.stringify(cases.at(-1)));
            tap(2);tap(3);
        }
        check(13,1,'back');
        tap(4,2600,500);tap(4,800,1500);check(0,0,'reboot');
        tap(1);tap(1);tap(3);tap(1);tap(1);tap(3);check(13,1,'reloaded');
        tap(3);check(14,0,'restoredStars');return;
    }
    if(process.env.RUSH||process.env.TRIALS){
        const menu=()=>{
            tap(1);tap(1);tap(3);check(8,0,'club');
            tap(1);tap(1);tap(3);
        };
        tap(2);tap(3);check(0,0,'homeAgain');menu();
        if(process.env.RUSH){
            check(13,0,'open');
            tap(3);check(4,0,'fight');
            let waves=[],previous=0;
            for(let n=0;n<10000;n++){
                view=ram();
                if(value("page")!==4)break;
                assert.equal(value("mode"),1);
                const phase=value("phase"),z=value("zone"),tag=String(z).padStart(2,"0");
                if(value("boss")){
                    if(phase>=86&&phase<92&&!seen.has(tag)){shot("duel"+tag);seen.add(tag)}
                    if(value("boss.weak")&&!seen.has("weak"+tag)){shot("weak"+tag);seen.add("weak"+tag)}
                    if(value("boss.locked")&&phase>=48&&phase<66&&!seen.has("hard"+tag)){
                        shot("hard"+tag);seen.add("hard"+tag);
                    }
                }
                if(value("cleared")!==previous){
                    assert.equal(z,previous++);
                    assert.equal(value("boss"),0);
                    assert.equal(value("stamps"),previous*3);
                    assert.equal(value("plane_kills"),previous);
                    waves.push({zone:z+1,elapsed:value("elapsed"),hits:value("hits"),shots:value("shots"),hp:value("lives")});
                    console.log("WAVE",JSON.stringify(waves.at(-1)));save(waves);
                }
                evade();step(49);
            }
            set(0);step(900);view=ram();
            assert.equal(waves.length,12);assert.equal(value('kills'),12);
            assert.equal(value('stamps'),36);check(7,0,'rushWin');
            tap(2);tap(3);check(13,0,'rushBack');
            passed.push('12 consecutive guardians');return;
        }
        check(13,1,'trials');tap(1);tap(3);check(13,0,'locked');tap(2);
        tap(3);check(14,0,'duel');
        for(let z=1;z<12;z++)tap(2);
        check(14,11,'last');tap(3);check(4,0,'lastBattle');
        for(let mode=2;mode<=7;mode++){
            if(mode!==2){
                menu();
                for(let j=2;j<mode;j++)tap(2);
                tap(3);check(4,0,'start'+mode);
            }
            step(mode===4?1010:480);view=ram();shot('trial'+mode);
            assert.equal(value('mode'),mode);
            if(mode===2)assert.equal(value('zone'),11);
            if(mode===4)assert(value('lava')>-95*16);
            if(mode===5)assert.equal(value('lives'),1);
            if(mode===7)assert(value('spread')&&value('magnet'));
            tap(3);check(5,0,'pause'+mode);view=ram();
            let elapsed=value('elapsed');step(490);view=ram();assert.equal(value('elapsed'),elapsed);
            tap(2);tap(3);check(4,0,'retry'+mode);view=ram();
            assert.equal(value('mode'),mode);assert(value('elapsed')<elapsed);
            if(mode===2)assert.equal(value('zone'),11);
            if(mode===4){
                step(4500);check(6,0,'lavaLoss');
                tap(2);tap(3);check(13,3,'returnToTrials');
                tap(2);tap(3);
            }
            tap(3);tap(1);tap(3);check(0,0,'exit'+mode);
        }
        menu();tap(2);tap(3);view=ram();
        for(let i=0;i<1300&&value("page")===4;i++){
            set(decide());step(49);view=ram();
            if(value("elapsed")>3290&&!seen.has('lastSeconds')){shot("countdown");seen.add('lastSeconds')}
        }
        set(0);step(700);view=ram();check(7,0,'sprintWin');
        assert.equal(value('elapsed'),3600);
        assert(value("high")>=1800);
        const best=view.readUInt32LE(addr+o.records+52);
        assert(best&&best===value("points"));
        passed.push('sprint peak '+value('high'));
        tap(3);view=ram();
        for(let i=0;i<61&&value("page")===4;i++){step(1000);view=ram()}
        step(650);check(6,0,'idleSprint');view=ram();
        assert.equal(view.readUInt32LE(addr+o.records+52),best);
        tap(2);tap(3);check(13,2,'sprintBest');
        tap(4,2600,500);tap(4,800,1500);check(0,0,'reboot');
        menu();tap(2);check(13,2,'sprintRestored');return;
    }
    if(process.env.REVISIT){
        const destination=Number(process.env.REVISIT)-1;
        assert(destination>=0&&destination<=level&&destination+1===count);
        while(level>destination){tap(1);level--}
        check(1,destination,"replayMap");
    }
    if(process.env.ENDLESS){
        tap(1);tap(3);tap(2);tap(3);
        view=ram();assert.equal(value("route"),-1);
        let milestone=0,score=0;
        for(let i=0;i<3200&&value("page")===4&&value("high")<6200;i++){
            set(decide());step(49);view=ram();
            assert(value("points")>=score);
            score=value("points");
            if(value("high")>=(milestone+1)*1000+34){
                milestone++;
                shot("mile"+milestone);
            }
            for(const k of ["rocket","rotor","star","boots","slow","ice"]){
                if(!seen.has(k)&&value(k)>0)seen.add(k);
                else if(value(k)>0&&!seen.has("active"+k)){shot("active"+k);seen.add("active"+k)}
            }
        }
        set(0);step(550);view=ram();
        console.log("ENDLESS",milestone,value("high"),score);
        assert(milestone>=3&&score>value("high"));
        if(value("page")===4){tap(3);tap(1);tap(3)}
        else {check(6,0,'end');tap(2);tap(3)}
        check(0,0,'homeAgain');
        tap(1);tap(1);tap(3);tap(2);tap(2);tap(3);
        check(11,0,'highScore');
        tap(4,2600,500);tap(4,800,1500);check(0,0,'afterPower');
        tap(1);tap(1);tap(3);tap(2);tap(2);tap(3);check(11,0,'restored');
        passed.push('endless to '+milestone+' milestones, '+score+' points');
        return;
    }
    for(;level<count;){
        tap(3,60,44);
        if(process.env.REPLAY&&!level&&!retries){
            step(390);shot('hi');step(327);shot('lo');step(180);shot('floor');
        }
        view=ram();
        if(value('page')!==4||value('route')!==level)throw Error('bad launch '+level);
        let n=0;
        while(value('page')===4&&++n<4000){
            let k=decide();
            if(retries>2&&value('age')%51<(retries%6)*3)k=0;
            set(k);step(49);view=ram();
            if(process.env.STAMP_EDGE&&value('page')===4){
                assert.equal(value('magnet'),0);
                if(value('stamps')===9)shot('nine');
                if(value('stamps')===10){
                    if(!seen.has('stampStar')){
                        passed.push('stamp star at step '+n);
                        seen.add('stampStar');
                    }
                    shot('ten');
                }
            }
            if(value('page')===4&&value('perfect')>0){
                const chain=value('chain');
                if(chain>shown&&chain<=6){
                    shown=chain;shot('streak'+chain);
                }
                if(chain===3)assert(value('magnet')>0);
                if(chain===6&&value('perfect')>21)assert(value('magnet')>0);
            }
            if(value('boss')>0&&value('phase')>=48&&value('phase')<60&&!seen.has('guard'+level)){
                shot('guard'+String(Math.floor(level/5)).padStart(2,'0'));seen.add('guard'+level);
            }
            if(value('boss')>0&&value('phase')>=85&&value('phase')<92&&!seen.has('attack'+level)){
                shot('attack'+String(Math.floor(level/5)).padStart(2,'0'));seen.add('attack'+level);
            }
            if(level===0&&value('page')===4){
                if(n===9)shot("intro");
                if(n===27)shot('tutorial');
                if(n===137)shot('rising');
                if(n===345)shot("sky");
                if(n===264)shot('island');
                if(value('high')>value('goal')-64&&value('high')<value('goal'))shot('dock');
                if(value('y')/16>value('goal'))shot('approach');
            }
            if(value("page")===4){
                for(const name of ["rocket","rotor","boots","slow","star","portal","ice","chute","kills","frenzy","rainbow","bonus_time","spread","charge","stomps"]){
                    if(!seen.has(name)&&value(name)>(name==="chute"?1:0)){
                        shot("effect-"+name);seen.add(name);
                    }
                }
            }
            if(process.env.BEETLES){
                if(n===40)shot('approachBeetle');
                if(value('stomps')===1&&!seen.has('one')){shot('one');seen.add('one')}
                if(value('stomp_chain')>=2){
                    assert(value('stomps')>=2);step(65);shot("two");set(0);step(400);shot('springExit');
                    passed.push("two spring beetles by steering");return;
                }
                if(value('high')>780)throw Error("missed beetle combo "+value('stomps'));
            }
            if(process.env.BRANCH){
                if(value('portal')>12)shot('gate');
                if(value('rocket')>180){
                    shot('booster');
                    if(value('rocket')<190&&seen.has('portal')){
                        set(0);step(100);passed.push("portal and rocket by steering");return;
                    }
                }
                if(value('high')>1200)throw Error("missed shortcut "+[...seen]);
            }
            if(n===290&&level%5===0)shot('zone'+String(level/5).padStart(2,'0'));
        }
        set(0);step(420);view=ram();
        let a={route:level+1,page:value('page'),height:value('high'),stars:value('award'),
             stomps:value("stomps"),shots:value('shots'),planeKills:value('plane_kills'),guard:value('bossMax'),guardLeft:value('boss'),
             stamps:value('stamps'),mark:value('mark'),hits:value('hits'),steps:n,jumps:value('jumps'),
             heightAtExit:value('y')/16,goal:value('goal'),streak:value('longest'),score:value("points"),kills:value("kills")};
        if(a.page===7&&(a.heightAtExit!==a.goal||a.jumps<18))throw Error('invalid delivery');
        if(a.page===7&&a.route%5===0)assert(a.guard>0&&a.guardLeft===0&&a.planeKills>=1);
        console.log("FLIGHT",a.route,a.page,a.stars,n);attempts.push(a);save(attempts);
        if(process.env.STAMP_EDGE){
            assert.equal(a.mark,10);
            assert(a.page===7&&a.streak<3&&a.stamps>=10&&a.stars===2+(a.hits===0));
            passed.push('route 1 stamp star without magnet');
            step(1200);shot('stampResult');
        }
        if(value('page')===7&&a.stars<3&&process.env.PERFECT&&retries<14){
            tap(2);
            retries++;
        }else if(value('page')===7){
            if(process.env.REVISIT){
                assert.equal(a.stars,3);assert.equal(a.hits,0);
                step(700);shot('stars');
            }
            if(level%5===4||level===0)shot('delivered'+(level+1));
            passed.push('delivery '+(level+1));
            level++;retries=0;
        }else if(value('page')===6&&retries<16){
            retries++;
        }else throw Error('pilot failed '+JSON.stringify(a));
    }
}
