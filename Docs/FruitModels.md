# 나무 과일 블렌더 모델

2026-12-29 · 모델, 아이콘, 임포트, 나무와 과일관 연결까지 끝났다.

- 과일 5종: Pear 배, Peach 복숭아, Orange 오렌지, Cherry 체리, Persimmon 감. 크기와 원점은 SM_Apple 기준.
- 나무 5종: SM_<과일>Tree. 줄기와 원점은 SM_OrchardTree와 같다. 따는 과일은 나무 메시에 넣지 않았고, 달릴 자리는 목록의 `fruit_at`에 언리얼 축으로 있다.
- 폴더는 모두 `Object/Collectible`. 원본 `ArtSource/Fruits.blend`, 목록 `ArtSource/Fruits.json`, 아이콘 `ArtSource/Icons/T_<과일>.png`
- 다시 만들기: `blender --background --factory-startup --python Tools/Art/build_fruits.py -- export`, 아이콘은 `-- icons`. export는 Fruits.blend를 덮어쓴다.
- 검사: `verify_new_art.py -- Fruits`로 FBX 10개 확인. 언리얼에서는 `Town.FruitGallery`로 확인했다.
- 임포트는 `import_orchard.py`에 `-ArtGroup=Fruits`. 이어서 `Tools/Town/place_fruits.py`가 섬의 사과나무 15그루 중 10그루를 바꾸고 과일관 전시대 5개를 채운다. 새로 심거나 옮긴 나무는 없다. `L_Orchard`를 다시 만들었다면 이 스크립트도 다시 실행한다.
- 배치: 배 BeeLane·NorthBay, 복숭아 Spring·WestBeach, 오렌지 Boardwalk·EastBeach, 체리 Picnic·EastBay, 감 Grove·SouthBay. 나머지 5그루는 사과다.
- 나무 한 그루의 과일은 `ATownAppleTree::Kind`로 정한다. 값(배 30, 복숭아 40, 오렌지 35, 체리 45, 감 35닢)은 확인받지 않은 기본값이다.
