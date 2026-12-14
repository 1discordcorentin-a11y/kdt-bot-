"""Deterministic low-level measurements. Semantic interpretation is agent-authored."""
import argparse
import json
from pathlib import Path
from PIL import Image, ImageChops, ImageStat

def analyze(path):
    image = Image.open(path).convert('RGB')
    small = image.copy()
    small.thumbnail((512, 512))
    colors = small.quantize(colors=12).convert('RGB').getcolors(small.width*small.height)
    gray = image.convert('L')
    edges_x = ImageChops.difference(gray.crop((1,0,image.width,image.height)),gray.crop((0,0,image.width-1,image.height)))
    edges_y = ImageChops.difference(gray.crop((0,1,image.width,image.height)),gray.crop((0,0,image.width,image.height-1)))
    xs = [ImageStat.Stat(edges_x.crop((x,0,x+1,edges_x.height))).mean[0] for x in range(edges_x.width)]
    ys = [ImageStat.Stat(edges_y.crop((0,y,edges_y.width,y+1))).mean[0] for y in range(edges_y.height)]
    return {'width': image.width, 'height': image.height, 'dominant_colors': [
        {'hex':'#%02x%02x%02x'%c, 'fraction':n/(small.width*small.height)} for n,c in sorted(colors,reverse=True)],
        'vertical_edge_candidates': sorted(range(len(xs)),key=xs.__getitem__,reverse=True)[:20],
        'horizontal_edge_candidates': sorted(range(len(ys)),key=ys.__getitem__,reverse=True)[:20],
        'limitations': 'No OCR, automatic bounding boxes, font identification, or semantic recognition. Edge candidates are boundaries between adjacent pixels.'}

if __name__ == '__main__':
    p=argparse.ArgumentParser();p.add_argument('image');p.add_argument('--out',required=True);a=p.parse_args()
    Path(a.out).write_text(json.dumps(analyze(a.image),indent=2),encoding='utf-8')
