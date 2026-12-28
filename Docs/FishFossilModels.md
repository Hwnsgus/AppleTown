# 실물풍 물고기 20종과 공룡 화석 14종

2026-12-29 · 블렌더 모델, 아이콘, 전시대 자리와 게임에 넣은 방법의 기록이다.

## 파일

| 항목 | 위치 |
| --- | --- |
| 물고기 모양 / 내보내기 | `Tools/Art/fish.py` / `Tools/Art/build_fish.py` |
| 화석 모양 / 내보내기 | `Tools/Art/bones.py` / `Tools/Art/build_fossils.py` |
| 원본과 목록 | `ArtSource/Fish.blend`, `Fish.json`, `Fossils.blend`, `Fossils.json` |
| 전시대 | `Tools/Art/museum_halls.py`, `ArtSource/Museum.blend` |
| 미리보기 | `Docs/Gallery/RealFish.png`, `DinoSkulls.png`, `DinoSkeletons.png`, `MuseumFish20.png`, `MuseumFossil20.png` |

목록의 `label`은 한글 이름, `hint`는 한 줄 설명, `water`는 사는 곳(강/바다)이다. `tiles`가 있는 것은 가구다.

## 규격

- 물고기: 원점은 몸통 중심, 머리는 -X. 길이 38~50cm, 한 마리 약 1만 삼각형. 전시대 윗면 72.
- 머리뼈와 `SM_FossilCommon`: 바닥이 원점보다 15.5cm 아래로 `SM_FossilAmmonite`와 같다. 받침까지 폭 50, 깊이 40 안팎. 전시대 윗면 75.
- 전신 골격: 2x1칸 가구. 원점은 바닥 중심, 받침은 기존 `SM_Bones*`와 같은 모양이다.
- `Minnow`, `Carp`, `Koi`는 이름을 그대로 두고 모양과 아이콘만 바꿨다. 예전 모양은 `ArtSource/Items.blend`에 남아 있으므로 Items 묶음을 다시 내보내면 옛 모양이 새 FBX를 덮는다. 그 뒤에는 `build_fish.py`를 다시 실행한다.
- 가방에서는 모든 화석이 `T_Fossil.png` 하나를 함께 쓴다. 종류별 아이콘은 도감과 가구 목록용이다.

## 물고기

| ID | 이름 | 설명 | 사는 곳 |
| --- | --- | --- | --- |
| `Minnow` | 피라미 | 은빛 비늘이 물결처럼 반짝여요. | 강 |
| `Carp` | 붕어 | 수련 잎 그늘을 좋아하는 물고기예요. | 강 |
| `Koi` | 비단잉어 | 하얀 몸에 붉은 무늬가 한 마리마다 달라요. | 강 |
| `Trout` | 무지개송어 | 옆구리를 따라 분홍빛 띠가 흘러요. | 강 |
| `Salmon` | 연어 | 바다에서 자라 태어난 강으로 돌아와요. | 강 |
| `Bass` | 배스 | 옆줄을 따라 짙은 띠가 이어져요. | 강 |
| `Mandarin` | 쏘가리 | 표범 같은 무늬로 바위틈에 숨어요. | 강 |
| `Pike` | 강꼬치고기 | 납작한 주둥이로 순식간에 물어요. | 강 |
| `Bluegill` | 블루길 | 아가미 뒤에 짙은 점이 하나 있어요. | 강 |
| `Goldfish` | 금붕어 | 살랑거리는 꼬리가 꽃잎 같아요. | 강 |
| `Guppy` | 구피 | 몸보다 화려한 꼬리를 펼쳐요. | 강 |
| `Loach` | 미꾸라지 | 미끌미끌, 진흙 속이 제일 편해요. | 강 |
| `Catfish` | 메기 | 긴 수염으로 어두운 강바닥을 더듬어요. | 강 |
| `Eel` | 뱀장어 | 강에서 살다가 먼바다로 떠나요. | 강 |
| `Clown` | 흰동가리 | 말미잘 사이를 집처럼 드나들어요. | 바다 |
| `Angel` | 제왕엔젤피시 | 노란 몸에 푸른 줄무늬가 또렷해요. | 바다 |
| `Tang` | 블루탱 | 새파란 몸에 노란 꼬리가 반짝여요. | 바다 |
| `Puffer` | 복어 | 놀라면 몸을 둥글게 부풀려요. | 바다 |
| `Bream` | 참돔 | 분홍 비늘에 푸른 점이 별처럼 박혔어요. | 바다 |
| `Flounder` | 넙치 | 두 눈이 모두 왼쪽에 모여 있어요. | 바다 |

## 화석

| ID | 이름 | 설명 | 삼각형 |
| --- | --- | --- | --- |
| `FossilSkullRex` | 티라노사우루스 머리뼈 | 바나나만 한 이빨이 줄지어 있어요. | 10,528 |
| `FossilSkullBaryonyx` | 바리오닉스 머리뼈 | 악어처럼 긴 주둥이로 물고기를 잡았어요. | 11,744 |
| `FossilSkullRaptor` | 벨로키랍토르 머리뼈 | 커다란 눈구멍에서 날쌘 눈빛이 느껴져요. | 10,848 |
| `FossilSkullTricera` | 트리케라톱스 머리뼈 | 뿔 세 개와 넓은 목 장식이 그대로예요. | 10,324 |
| `FossilSkullPachy` | 파키케팔로사우루스 머리뼈 | 둥근 정수리가 헬멧처럼 두꺼워요. | 10,016 |
| `FossilSkullPara` | 파라사우롤로푸스 머리뼈 | 긴 볏으로 나팔 같은 소리를 냈대요. | 10,080 |
| `FossilSkullAnkylo` | 안킬로사우루스 머리뼈 | 머리까지 오돌토돌한 갑옷을 둘렀어요. | 9,888 |
| `FossilSkullBrachio` | 브라키오사우루스 머리뼈 | 높은 나무의 잎을 훑어 먹던 이빨이에요. | 10,656 |
| `FossilCommon` | 화석 | 돌 속에 무언가 묻혀 있어요. | 2,016 |
| `BonesSpino` | 스피노사우루스 골격 모형 | 등에 커다란 돛을 달았어요. | 25,828 |
| `BonesAnkylo` | 안킬로사우루스 골격 모형 | 꼬리 끝의 곤봉이 묵직해요. | 34,454 |
| `BonesPara` | 파라사우롤로푸스 골격 모형 | 뒤로 뻗은 볏이 멋져요. | 24,804 |
| `BonesPachy` | 파키케팔로사우루스 골격 모형 | 단단한 머리로 힘을 겨뤘대요. | 23,964 |
| `BonesPtera` | 프테라노돈 골격 모형 | 얇은 뼈로 하늘을 날았어요. | 21,960 |
| `BonesPlesio` | 플레시오사우루스 골격 모형 | 네 지느러미로 바다를 헤엄쳤어요. | 29,474 |

## 전시대 13~20번

1~12번은 그대로다. 좌표는 `MuseumHalls.json`과 같은 축(X는 뒷벽 쪽, Y는 화면 오른쪽)이다.

| 번호 | 물고기관 (윗면 72) | 화석관 (윗면 75) |
| --- | --- | --- |
| 13 | -950, -750 | -950, -750 |
| 14 | -950, -450 | -950, -450 |
| 15 | -950, -150 | -950, 450 |
| 16 | -950, 150 | -950, 750 |
| 17 | -950, 450 | 350, -1050 |
| 18 | -950, 750 | 350, 1050 |
| 19 | -350, -850 | -250, -1050 |
| 20 | 350, -850 | -250, 1050 |

`MuseumHalls.json`은 고치지 않았다. `build_museum.py -- export --again --layout-to 파일`은 배치를 다른 파일에 쓰고, `check_museum_layout.py 파일`은 그 파일을 검사한다.

## 다시 만들기

`blender --background --factory-startup --python Tools/Art/build_fish.py -- export` (화석은 `build_fossils.py`). 아이콘은 `-- icons 0 2`와 `-- icons 1 2`처럼 나눠 동시에 돌릴 수 있다. 머리뼈 조각은 느려서 `FOSSIL_CACHE`에 폴더를 지정하면 결과를 다시 쓴다.

## 확인

- 통과: 내보낸 FBX와 원본 대조(물고기 20, 화석 15, 박물관 22개), 전시실 4곳의 겹침과 통로 검사, 아이콘 35장 눈으로 확인.
- 통과: 언리얼 전시실, 기증 화면, 도감, 가방에서 본 모습과 연못·바다낚시, 기증 자동 검사.

## 게임에 넣기

- 임포트: `import_orchard.py`에 `-ArtGroup=Fish`, `-ArtGroup=Fossils`, 방은 `-ArtGroup=Museum -ArtOnly=SM_RoomFish,SM_RoomFossil`. `Items` 묶음을 다시 내보내면 예전 피라미, 붕어, 비단잉어로 돌아가므로 그 뒤에 `build_fish.py`를 다시 돌린다.
- 전시대: `Tools/Town/place_finds.py`. `-nullrhi`로 `-ExecutePythonScript`를 쓰면 맵을 열 때 멈추므로 `-RenderOffscreen`을 쓴다.
- 이름, 값, 무는 비율은 `Core/Inventory/TownItems`, 골격 모형 제작법은 `Core/Crafting/TownRecipes`에 있다.

## 전시대에 올릴 때

카메라가 위에서 내려다보므로 물고기를 세워 두면 등만 보인다. 미리보기에서는 원점을 윗면보다 13cm 위에 두고, 옆면이 화면을 향하도록 X축으로 45도 눕혔다. 게임의 `ATownExhibit`도 같은 각도로 눕힌다. 머리뼈는 원점을 윗면보다 15.5cm 위에 둔다.
