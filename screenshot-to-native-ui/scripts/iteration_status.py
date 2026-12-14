import argparse
import json
from pathlib import Path

def status(scores, target=.98, maximum=15, tolerance=.0005):
    if not 0 <= target <= 1 or maximum < 1 or tolerance < 0: raise ValueError('Invalid iteration settings')
    if not scores:return 'continue'
    if scores[-1]>=target:return 'target'
    if len(scores)>=maximum:return 'iteration_limit'
    if len(scores)>=3 and max(scores[-3:])-min(scores[-3:])<=tolerance:return 'plateau'
    return 'continue'

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('reports',nargs='+');p.add_argument('--target',type=float,default=.98);p.add_argument('--maximum',type=int,default=15);a=p.parse_args()
    scores=[json.loads(Path(r).read_text())['ssim'] for r in a.reports];print(json.dumps({'status':status(scores,a.target,a.maximum),'scores':scores}))
