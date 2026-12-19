// Bundle with esbuild in the private author archive. No CDN, cookies or analytics.
import * as T from 'three';
import { OrbitControls } from 'three/addons/controls/OrbitControls.js';
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js';
import { RoomEnvironment } from 'three/addons/environments/RoomEnvironment.js';

const el=id=>document.getElementById(id);
const container=el('stage'), status=el('state'), reduce=matchMedia('(prefers-reduced-motion: reduce)').matches;
const posters=Array.from(document.querySelectorAll('.gallery button'));
let galleryIndex=0;
function magnify(on,x=.5,y=.5){
    const windowEl=el('imageArea'),picture=el('enlarged');
    windowEl.classList.toggle('detail',on);
    el('actual').setAttribute('aria-pressed',String(on));
    el('actual').textContent=on?'适应屏幕':'原尺寸';
    windowEl.scrollLeft=on?x*picture.clientWidth-windowEl.clientWidth*.5:0;
    windowEl.scrollTop=on?y*picture.clientHeight-windowEl.clientHeight*.5:0;
}
el('actual').onclick=()=>magnify(!el('imageArea').classList.contains('detail'));
el('enlarged').onclick=e=>{
    const box=e.currentTarget.getBoundingClientRect();
    magnify(!el('imageArea').classList.contains('detail'),(e.clientX-box.left)/box.width,(e.clientY-box.top)/box.height);
};
function poster(i){
    magnify(false);
    galleryIndex=(i+posters.length)%posters.length;
    const button=posters[galleryIndex];
    el('enlarged').src=button.firstElementChild.src;
    el('legend').textContent=button.textContent;
    el('enlarged').alt=button.textContent;
    if(!el('dialog').open)el('dialog').showModal();
}
posters.forEach((b,i)=>b.onclick=()=>poster(i));
el('previous').onclick=()=>poster(galleryIndex-1);
el('next').onclick=()=>poster(galleryIndex+1);
el('close').onclick=()=>el('dialog').close();
document.addEventListener('keydown',e=>{
    if(!el('dialog').open)return;
    if(e.key=='ArrowLeft')poster(galleryIndex-1);
    if(e.key=='ArrowRight')poster(galleryIndex+1);
});
function readModel(){
    const tag=el('mesh');
    const text=atob(tag.textContent.trim()),bytes=new Uint8Array(text.length);
    tag.remove();
    for(let i=0;i<text.length;i++)bytes[i]=text.charCodeAt(i);
    // Export the embedded copy even when the HTML travels alone or WebGL is disabled.
    const link=document.querySelector('a[download]');
    const blobURL=URL.createObjectURL(new Blob([bytes],{type:'model/gltf-binary'}));
    link.href=blobURL;
    addEventListener('pagehide',event=>{if(!event.persisted)URL.revokeObjectURL(blobURL)});
    return bytes;
}
function run(bytes){
    const renderer=new T.WebGLRenderer({antialias:true,alpha:true,powerPreference:'high-performance'});
    renderer.setPixelRatio(Math.min(devicePixelRatio,2));
    renderer.outputColorSpace=T.SRGBColorSpace;
    renderer.toneMapping=T.ACESFilmicToneMapping;
    renderer.toneMappingExposure=1;
    renderer.shadowMap.enabled=true;
    renderer.shadowMap.type=T.PCFSoftShadowMap;
    renderer.domElement.setAttribute('aria-label','可拖动旋转的智慧宿舍模型');
    container.prepend(renderer.domElement);
    const scene=new T.Scene(), camera=new T.PerspectiveCamera(35,1,.025,100);
    const orbit=new OrbitControls(camera,renderer.domElement);
    orbit.minDistance=.135;
    orbit.maxDistance=36;
    orbit.maxPolarAngle=Math.PI*.51;
    orbit.screenSpacePanning=true;
    const pm=new T.PMREMGenerator(renderer);
    const room=new RoomEnvironment();
    scene.environment=pm.fromScene(room,.03).texture;
    scene.environmentIntensity=.66;
    pm.dispose();room.dispose();
    scene.add(new T.HemisphereLight(0xfafaff,0xc9b596,.54));
    const sun=new T.DirectionalLight(0xfff0da,2.46);
    sun.position.set(-6,13,-6);
    sun.target.position.set(0,0,-3.2);
    sun.shadow.camera.left=-7;sun.shadow.camera.right=7;
    sun.shadow.camera.top=7;sun.shadow.camera.bottom=-7;
    sun.shadow.camera.near=.3;sun.shadow.camera.far=36;
    sun.shadow.camera.updateProjectionMatrix();
    sun.shadow.normalBias=.01;sun.shadow.bias=-.00017;sun.shadow.mapSize.set(2048,2048);
    sun.castShadow=true;
    scene.add(sun,sun.target);
    const fill=new T.DirectionalLight(0xc7e7ff,.48);
    fill.position.set(3,5,6);scene.add(fill);
    const ground=new T.Mesh(new T.PlaneGeometry(160,160),new T.ShadowMaterial({opacity:.117,color:0x332c22}));
    ground.position.y=-.145;ground.rotation.x=-Math.PI/2;ground.receiveShadow=true;scene.add(ground);
    let model,parts,flight,shut,doorPose=0,view=0,raf=0,previous=0;
    const vec=(...a)=>new T.Vector3(...a);
    const views=[
        [[10.7,14.2,3.48],[0,1.05,-3.12],36],
        [[0,20.15,-3.42],[0,.3,-3.42],38],
        [[-1.7,2.49,3.96],[-.36,1.18,-.32],48],
        [[.68,5.4,-1.93],[.98,.93,-1.13],48],
        [[.12,1.47,-2.63],[.03,1.34,-6.24],84],
        [[.35,1.19,-6.14],[-1.49,1.12,-5.37],68],
        [[.26,1.44,-7.16],[-1.48,1.22,-7.46],82],
        [[-.41,1.5,-7.48],[1.56,1.23,-7.49],80],
        [[-1.023,1.119,-3.566],[-1.23,.824,-3.596],34],
        [[-1.081,1.366,-5.869],[-1.491,1.345,-5.924],41]
    ];
    const pressed=(id,on)=>el(id).setAttribute('aria-pressed',String(on));
    const act=id=>el(id).getAttribute('aria-pressed')=='true';
    function update(){
        if(!raf)raf=requestAnimationFrame(render);
    }
    function visible(){
        if(!model)return;
        const cut=act('cut'),upper=act('upper');
        for(const g of parts){
            g.visible=true;
            if(cut&&g.name=='ceiling')g.visible=false;
            if(cut&&g.name=='leftwall'&&camera.position.x<-.1)g.visible=false;
            if(cut&&g.name=='rightwall'&&camera.position.x>.1)g.visible=false;
            if(!upper&&g.name.endsWith('_upper'))g.visible=false;
        }
    }
    function render(now){
        raf=0;
        if(flight){
            const s=Math.max(0,Math.min(1,(now-flight.start)/670)), k=s*s*(3-2*s);
            orbit.target.lerpVectors(flight.from,flight.to,k);
            camera.position.lerpVectors(flight.pos,flight.dest,k);
            camera.fov=flight.fov*(1-k)+flight.angle*k;camera.updateProjectionMatrix();
            if(s>=1)flight=null;else update();
        }
        if(shut){
            const angle=act('door')?1.5707963:0;
            const diff=angle-doorPose,step=reduce?2:Math.min(.11,(now-previous)*.0034);
            doorPose+=Math.min(Math.abs(diff),step)*Math.sign(diff);
            shut.rotation.y=doorPose;if(Math.abs(diff)>.001)update();
        }
        previous=now;
        visible();orbit.update();renderer.render(scene,camera);
    }
    orbit.addEventListener('change',update);
    orbit.addEventListener('start',()=>{flight=null});
    const nav=[...document.querySelectorAll('[data-pose]')];
    function pose(i,anim=true){
        view=i;
        const [eye,to,fov]=views[i];
        const target=vec(...to);
        const factor=i<=1?Math.max(1,(i===0?1.35:.61)/camera.aspect):1;
        const where=vec(...eye).sub(target).multiplyScalar(factor).add(target);
        const angle=i>=8?Math.max(fov,Math.atan(.597/camera.aspect)*360/Math.PI):i>=4?Math.min(112,Math.max(58,fov+Math.min(9,16*(1.5-camera.aspect)))):fov;
        if(i===1)where.z+=.001;
        if(anim&&!reduce&&i<=3&&camera.position.distanceTo(orbit.target)>3.6){
            flight={from:orbit.target.clone(),to:target,pos:camera.position.clone(),dest:where,start:performance.now(),fov:camera.fov,angle};
        }else{
            flight=null;
            orbit.target.copy(target);camera.position.copy(where);camera.fov=angle;camera.updateProjectionMatrix();
        }
        pressed('cut',i<2||i===3);
        pressed('upper',i!==5&&i<8);
        pressed('door',i!==2);
        nav.forEach((n,k)=>n.setAttribute('aria-pressed',String(i===k)));
        el('description').textContent=nav[i].dataset.note;
        update();
    }
    function resize(){
        const w=container.clientWidth,h=container.clientHeight;
        if(!w||!h)return;
        camera.aspect=w/h;camera.updateProjectionMatrix();renderer.setSize(w,h,false);update();
    }
    new ResizeObserver(resize).observe(container);resize();
    nav.forEach((n,i)=>n.onclick=()=>pose(i));
    for(const id of ['door','cut','upper'])el(id).onclick=()=>{pressed(id,!act(id));update()};
    el('reset').onclick=()=>pose(0,false);
    el('full').onclick=()=>{
        if(document.fullscreenElement)document.exitFullscreen();
        else el('viewer').requestFullscreen().catch(()=>{});
    };
    if(!document.fullscreenEnabled||!el('viewer').requestFullscreen)el('full').hidden=true;
    new GLTFLoader().parse(bytes.buffer,'',gltf=>{
        model=gltf.scene;parts=model.children;
        model.traverse(item=>{
            if(item.isMesh){
                item.castShadow=!item.material.transparent;item.receiveShadow=true;
                if(item.material.map)item.material.map.anisotropy=4;
            }
        });
        shut=model.getObjectByName('hinge');
        if(!shut)throw new Error('hinge');
        scene.add(model);status.hidden=true;
        el('viewer').classList.add('ready');
        pose(0,false);
    },fail);
}
function fail(err){
    status.textContent='此浏览器无法显示 3D 预览。可保存下方 GLB 用 Blender 打开，或查看实机画面。';
    console.error(err);
}
try{run(readModel())}catch(e){fail(e)}
