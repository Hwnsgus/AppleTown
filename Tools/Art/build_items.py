import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from meshkit import *
import collectibles

reset()
for i, obj in enumerate(collectibles.build()):
    export(obj,'Object/Collectible',((i-2)*85,0,20))
save('Items')
