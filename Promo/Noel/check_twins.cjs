// Local review for the downloadable, self-contained comparison. No network.
const {chromium}=require('playwright-core')
const fs=require('node:fs'),url=require('node:url'),path=require('node:path'),assert=require('node:assert/strict')
const root=path.resolve(__dirname,'../..')
const folder=process.argv.includes('--test')?'Runs/NoelTheater/twins':'宣传片/圣诞中侨'
const outfile=path.join(root,'Runs/NoelTheater/pairs')
fs.mkdirSync(outfile,{recursive:true})
;(async()=>{
const browser=await chromium.launch({headless:true,executablePath:process.env.CHROME_BINARY||'C:/Program Files/Google/Chrome/Application/chrome.exe',
    args:['--disable-background-networking','--no-first-run','--disable-gpu','--mute-audio']})
try{
 for(const [width,height] of [[1440,900],[824,720],[390,844],[360,740],[320,650]]){
    const page=await browser.newPage({viewport:{width,height},offline:true,isMobile:width<550,hasTouch:width<550})
    const errors=[]
    page.on('pageerror',e=>errors.push(e.toString()))
    page.on('request',r=>{if(/^https?:/.test(r.url()))errors.push(r.url())})
    await page.goto(url.pathToFileURL(path.join(root,folder,'一键入冬.html')).href)
    const slider=page.locator('#slider')
    const click=async b=>{if(width<550)await b.tap();else await b.click()}
    const scene=async id=>{
        await click(page.locator('nav button').nth(id))
        await page.waitForFunction(()=>[...document.images].every(im=>im.complete&&im.naturalWidth>0))
        assert.equal(await page.locator('#name').textContent(),['南门','钟楼','44 号楼','智慧宿舍','大草坪'][id])
        assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth+1))
        assert(await page.evaluate(()=>['back','front'].every(k=>document.getElementById(k).naturalWidth===1080&&document.getElementById(k).naturalHeight===1920)))
        assert(await page.evaluate(()=>['day','night'].every(k=>document.getElementById(k).href.startsWith('data:image/jpeg;base64,')&&document.getElementById(k).download.endsWith('.jpg'))))
        assert(await page.evaluate(()=>document.getElementById('front').src!==document.getElementById('back').src))
    }
    for(const i of [0,1,2,3,4])await scene(i)
    await page.screenshot({fullPage:true,path:path.join(outfile,width+'.jpg'),quality:92})
    for(const value of [1000,0,430]){
        await click(page.locator('[data-show="'+value+'"]'))
        assert.equal(await slider.inputValue(),String(value))
    }
    await slider.scrollIntoViewIfNeeded()
    const rect=await slider.boundingBox()
    const y=rect.y+rect.height*.45
    if(width>=550){
        await page.mouse.move(rect.x+rect.width*.43,y)
        await page.mouse.down()
        await page.mouse.move(rect.x+rect.width*.86,y,{steps:11})
        await page.mouse.up()
        assert(Math.abs(Number(await slider.inputValue())-860)<15)
        await slider.press('Home')
        assert.equal(await slider.inputValue(),'0')
        await slider.press('End')
        assert.equal(await slider.inputValue(),'1000')
    }else{
        await page.touchscreen.tap(rect.x+rect.width*.23,y)
        assert(Math.abs(Number(await slider.inputValue())-230)<18)
        await page.touchscreen.tap(rect.x+rect.width*.73,y)
        assert(Math.abs(Number(await slider.inputValue())-730)<18)
    }
    assert.deepEqual(errors,[])
    console.log(width,height,'OK')
    await page.close()
 }
}finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
