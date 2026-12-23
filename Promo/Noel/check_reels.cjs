// Offline smoke test. No network, system audio output or clipboard access.
const {chromium}=require('playwright-core')
const fs=require('node:fs'),url=require('node:url'),path=require('node:path'),assert=require('node:assert/strict')
const root=path.resolve(__dirname,'../..')
const test=process.argv.includes('--test')
const reports=path.join(root,'Runs','NoelTheater','proofs')
fs.mkdirSync(reports,{recursive:true})
;(async()=>{
const browser=await chromium.launch({headless:true,executablePath:process.env.CHROME_BINARY||'C:/Program Files/Google/Chrome/Application/chrome.exe',
 args:['--no-first-run','--disable-background-networking','--disable-gpu','--mute-audio']})
try{
 for(const [width,height,role] of [[1440,900,'portable'],[1120,725,'project'],[390,844,'portable'],[360,780,'project'],[320,704,'portable'],[744,980,'portable']]){
    const local=role==='portable'
    const base=test?path.join(root,'Runs/NoelTheater',role):path.join(root,local?'Release/圣诞中侨短片':'宣传片/圣诞中侨')
    const page=await browser.newPage({viewport:{width,height},offline:true,isMobile:width<540,hasTouch:width<540,acceptDownloads:false})
    const errors=[]
    page.on('pageerror',e=>errors.push(e.toString()))
    page.on('request',r=>{if(/^https?:/.test(r.url()))errors.push(r.url())})
    await page.addInitScript(()=>Object.defineProperty(navigator,'clipboard',{value:{writeText:async s=>{window.testText=s}}}))
    await page.goto(url.pathToFileURL(path.join(base,'看短片.html')).href)
    const snap=async suffix=>{
        assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth+1))
        assert(await page.locator('#error').isHidden())
        assert(await page.locator('.meta').evaluate(node=>node.clientHeight<=38))
        if(width>=350)assert(await page.locator('.toolbar').evaluate(node=>node.clientHeight<55))
        assert(await page.locator('nav img').evaluateAll(imgs=>imgs.length===4&&imgs.every(im=>im.naturalWidth>300)))
        await page.screenshot({fullPage:true,path:path.join(reports,width+'_'+suffix+'.jpg'),quality:92})
    }
    const click=async b=>{if(width<540)await b.tap();else await b.click()}
    await page.waitForFunction(()=>document.querySelector('video').readyState>=1)
    assert.equal(await page.locator('#sound').isVisible(),local)
    await snap('setup')
    for(const [slot,seconds] of [[0,20],[1,18],[2,24],[3,14]]){
        const item=page.locator('nav button').nth(slot)
        const itemTitle=await item.getAttribute('title')
        await click(item)
        await page.waitForFunction(seconds=>{
            const v=document.querySelector('video')
            return v.readyState>=2 && Math.abs(v.duration-seconds)<.08 && !v.paused && v.currentTime>.035
        },seconds,{timeout:12000})
        assert.equal(await item.getAttribute('aria-current'),'true')
        await page.locator('video').evaluate(v=>{v.pause();v.currentTime=4.31})
        await page.waitForFunction(()=>Math.abs(document.querySelector('video').currentTime-4.31)<.05&&!document.querySelector('video').seeking)
        assert.equal(itemTitle,await page.locator('h1').textContent())
        if(local){
            for(const mode of ['fx','mix']){
                await page.locator('#sound').selectOption(mode)
                await page.waitForFunction(()=>{const v=document.querySelector('video');return v.readyState>=2&&Math.abs(v.currentTime-4.31)<.04&&!v.seeking&&v.paused})
                const which=decodeURIComponent(await page.locator('video').getAttribute('src'))
                assert.equal(which.includes('仅环境音/'),mode==='fx')
            }
        }
        for(const key of local?['download','poster','crop']:['download','poster']){
            const href=await page.locator('#'+key).getAttribute('href')
            if(!test)assert.ok(fs.existsSync(path.join(base,href)),href)
        }
        await click(page.locator('#copy'))
        const copied=await page.evaluate(()=>window.testText)
        assert(copied.includes('游戏内取景')&&copied.includes('#校园建模'))
        if(slot===3)await snap('last')
    }
    const wrap=()=>page.locator('video').evaluate(v=>{v.currentTime=v.duration-.24;return v.play()})
    const mode=page.locator('#mode')
    assert.equal(await mode.inputValue(),'queue')
    await mode.selectOption('loop')
    await wrap()
    await page.waitForFunction(()=>{const v=document.querySelector('video');return v.loop&&v.duration===14&&v.currentTime<4&&!v.paused},null,{timeout:8000})
    await mode.selectOption('stop')
    await wrap()
    await page.waitForFunction(()=>document.querySelector('video').ended,null,{timeout:8000})
    await mode.selectOption('queue')
    await click(page.locator('nav button').nth(1))
    await page.waitForFunction(()=>{const v=document.querySelector('video');return v.readyState>=2&&v.duration===18&&!v.paused})
    await wrap()
    await page.waitForFunction(()=>{const v=document.querySelector('video');return v.readyState>=2&&v.duration===24&&v.currentTime>.03&&!v.paused})
    assert.equal(await page.locator('nav button').nth(2).getAttribute('aria-current'),'true')
    assert.deepEqual(errors,[])
    console.log(role,width,height,'4 films, sound, downloads, caption, layout, repeat, stop and queue OK')
    await page.close()
 }
}finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
