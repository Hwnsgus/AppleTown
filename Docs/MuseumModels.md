# 박물관 전시방 블렌더 모델

2026-12-28 · 게임에 들어가 있다. 방문 방법과 맵 고치기는 [시설](Services.md)을 본다.

## 방 구성

| 메시 | 크기 | 내용 |
| --- | --- | --- |
| SM_RoomMuseumHub | 10x6칸 | 기존 중앙 방에 왼쪽, 오른쪽, 뒷벽 통로를 낸 새 메시. 기존 SM_RoomMuseum은 그대로 있다. |
| SM_RoomFruit | 24x24칸 | 왼쪽 방. 온실과 큰 사과나무, 전시대 12개. 문은 오른쪽 벽. |
| SM_RoomFish | 24x24칸 | 오른쪽 방. 수조 벽과 연못, 전시대 12개. 문은 왼쪽 벽. |
| SM_RoomFossil | 24x24칸 | 위쪽 방. 지층 벽화와 뼈 받침, 전시대 12개. 문은 앞쪽. |

통로 안쪽 바닥에는 나가는 방향의 화살표 매트가 한 칸 있다. 방 메시는 다른 실내처럼 원점에 yaw 180으로 놓는다.

## 소품

- 화석 8종, `Object/Collectible`: FossilAmmonite, FossilTrilobite, FossilFish, FossilLeaf, FossilTooth, FossilFootprint, FossilEgg, FossilAmber. 원점은 바닥에서 12cm 위이며 일부 석판은 바닥에 조금 묻힌다.
- 배치용 9종, `Object/Furniture`, 원점은 바닥 중심, 앞은 -Y: PlushApple, AppleBasket, PlushKoi, FishBowl, PlushRex(1x1) · AppleCart, PlushWhale, PlushLongneck(2x1) · HornSkull(2x2).
- SM_FossilLongneck, `Object/Building/Interiors`: 화석을 모두 기증하면 나타낼 큰 뼈. 원점은 받침 윗면 중심이다.

## 파일

- 원본 `ArtSource/Museum.blend`, 목록 `ArtSource/Museum.json`, 배치 `ArtSource/Layout/MuseumHalls.json`, 아이콘 `ArtSource/Icons/T_<이름>.png`
- 스크립트 `Tools/Art/museum_halls.py`, `museum_props.py`, `build_museum.py`, `check_museum_layout.py`
- 다시 만들기: `blender --background --factory-startup --python Tools/Art/build_museum.py -- export --again`, 아이콘은 `-- icons`. 손으로 고친 Museum.blend가 있으면 덮어쓰므로 먼저 복사한다.

## 검사

- `verify_new_art.py -- Museum`: FBX 22개를 다시 읽어 크기, 삼각형 수, 정점색 확인
- `check_museum_layout.py`: 겹침, 문과 전시대 앞까지 걸어갈 수 있는지 확인
- 임포트, 카메라와 충돌은 `SubProject.Museum` 테스트와 `Town.MuseumGallery`로 확인했다. 성능은 재지 않았다. 전시방은 하나에 삼각형 20만~24만 개다.
- `Tools/Art/check_assets.py`는 아이콘 개수를 고정된 식으로 비교하므로 새 아이콘 17개를 반영해야 할 수 있다.
