"""Compare the supplied application crops, with explicit normalization and local checks."""
import json
import sys
from pathlib import Path
from PIL import Image, ImageDraw

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'screenshot-to-native-ui/scripts'))
from compare_images import compare

def verify():
    manifest=json.loads((ROOT/'demo/fidelity/references.json').read_text())
    out=ROOT/'demo/fidelity/final-comparison';out.mkdir(exist_ok=True)
    results=[]
    for suffix,scene,crop in manifest:
        ref=ROOT/'demo/captures'/('codex-clipboard-'+suffix+'.png')
        render=ROOT/'demo/fidelity/final'/(scene+'.png')
        r=compare(ref,render,out/scene,crop,True)
        results.append({'scene':scene,'reference_crop_ltrb':crop,'ssim':r['ssim'],'rgb_mae':r['rgb_mae_normalized']})
    # Crop equivalent regions after explicitly normalizing the reference window to the render.
    reference=Image.open(ROOT/'demo/captures/codex-clipboard-5edfc002-0a75-4cd7-bfc2-ca16c8f2aa1b.png').convert('RGB').crop((8,10,1142,753)).resize((1136,740),Image.Resampling.LANCZOS)
    final=Image.open(ROOT/'demo/fidelity/final/16-settings-advanced.png').convert('RGB')
    baseline=Image.open(ROOT/'demo/fidelity/baseline-16-settings-advanced.png').convert('RGB')
    regions={'heading':(298,99,510,141),'navigation':(30,126,248,334),'logo':(107,35,160,87),'toggle-and-label':(299,150,668,185),'key-badge':(575,270,667,301)}
    local=[]
    for name,box in regions.items():
        folder=out/'details'/name;folder.mkdir(parents=True,exist_ok=True)
        a=reference.crop(box);b=final.crop(box);old=baseline.crop(box)
        a.save(folder/'reference.png');b.save(folder/'final.png');old.save(folder/'before.png')
        after=compare(folder/'reference.png',folder/'final.png',folder/'after-metrics')
        before=compare(folder/'reference.png',folder/'before.png',folder/'before-metrics')
        sheet=Image.new('RGB',(a.width*3,a.height*9))
        for i,im in enumerate([a,old,b]):sheet.paste(im.resize((a.width*3,a.height*3),Image.Resampling.NEAREST),(0,i*a.height*3))
        sheet.save(folder/'reference-before-final.png')
        local.append({'region':name,'bounds_ltrb':box,'reference_normalization':'Crop [8,10,1142,753] then LANCZOS to 1136x740','before_ssim':before['ssim'],'final_ssim':after['ssim'],'before_rgb_mae':before['rgb_mae_normalized'],'final_rgb_mae':after['rgb_mae_normalized']})
    data={'whole_windows':results,'settings_detail_regions':local,'target':.98,'target_achieved':all(r['ssim']>=.98 for r in results),'notes':['All source window crops are manually estimated from the supplied images.','Only reference alignment is normalized for the detail checks; no blur is applied to renders.','Metrics do not establish exact original font or icon identity.','Dark backgrounds and compressed references limit interpretation of whole-window SSIM.']}
    (out/'summary.json').write_text(json.dumps(data,indent=2))
    print(json.dumps(data,indent=2))

if __name__=='__main__':verify()
