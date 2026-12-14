"""Explicitly aligned RGB error, 8x8 window SSIM, edge error and dHash."""
import argparse
import json
import math
from pathlib import Path
from PIL import Image, ImageChops, ImageEnhance, ImageFilter, ImageStat

def compare(reference, rendered, out, crop=None, resize=False):
    a=Image.open(reference).convert('RGB');b=Image.open(rendered).convert('RGB')
    if crop:
        if len(crop)!=4 or crop[0]<0 or crop[1]<0 or crop[2]>a.width or crop[3]>a.height or crop[2]<=crop[0] or crop[3]<=crop[1]:
            raise ValueError('Invalid reference crop')
        a=a.crop(crop)
    original_size=b.size
    if a.size != b.size:
        if not resize: raise ValueError('Image sizes differ. Align crops or explicitly use --resize-rendered.')
        b=b.resize(a.size,Image.Resampling.LANCZOS)
    diff=ImageChops.difference(a,b);stats=ImageStat.Stat(diff)
    mae=sum(stats.mean)/3/255;rmse=math.sqrt(sum(x*x for x in stats.rms)/3)/255
    ga=a.convert('L');gb=b.convert('L');ssims=[]
    for y in range(0,a.height,8):
        for x in range(0,a.width,8):
            box=(x,y,min(x+8,a.width),min(y+8,a.height));u=list(ga.crop(box).get_flattened_data());v=list(gb.crop(box).get_flattened_data());n=len(u)
            mu=sum(u)/n;mv=sum(v)/n;vu=sum((k-mu)**2 for k in u)/n;vv=sum((k-mv)**2 for k in v)/n;cov=sum((k-mu)*(l-mv) for k,l in zip(u,v))/n
            ssims.append(((2*mu*mv+6.5025)*(2*cov+58.5225))/((mu*mu+mv*mv+6.5025)*(vu+vv+58.5225)))
    def dhash(im):
        pix=list(im.resize((9,8),Image.Resampling.LANCZOS).get_flattened_data())
        return [pix[y*9+x]>pix[y*9+x+1] for y in range(8) for x in range(8)]
    edge=ImageStat.Stat(ImageChops.difference(ga.filter(ImageFilter.FIND_EDGES),gb.filter(ImageFilter.FIND_EDGES))).mean[0]/255
    out=Path(out);out.mkdir(parents=True,exist_ok=True)
    ImageEnhance.Contrast(diff).enhance(4).save(out/'difference.png');a.save(out/'reference-aligned.png');b.save(out/'rendered-aligned.png')
    report={'reference':str(reference),'rendered':str(rendered),'reference_crop_ltrb':crop,'rendered_original_size':original_size,'comparison_size':a.size,'resize_rendered':resize,'ssim':sum(ssims)/len(ssims),'rgb_mae_normalized':mae,'rgb_rmse_normalized':rmse,'edge_mae_normalized':edge,'dhash_similarity':1-sum(x!=y for x,y in zip(dhash(ga),dhash(gb)))/64,'ssim_method':'Mean of non-overlapping 8x8 grayscale windows, population variance, C1=6.5025 C2=58.5225; not interchangeable with Gaussian SSIM.','limitations':'Dark empty areas can inflate whole-window scores. Typography, semantic correctness, and component alignment require visual review.'}
    (out/'report.json').write_text(json.dumps(report,indent=2),encoding='utf-8');return report

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('reference');p.add_argument('rendered');p.add_argument('--out',required=True);p.add_argument('--crop',type=int,nargs=4);p.add_argument('--resize-rendered',action='store_true');a=p.parse_args()
    print(json.dumps(compare(a.reference,a.rendered,a.out,a.crop,a.resize_rendered),indent=2))
