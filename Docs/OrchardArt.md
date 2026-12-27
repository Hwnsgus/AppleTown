# 사과마을 모델과 효과음

![마을 전체 블렌더 장면](Gallery/Village.png)

[OrchardVillage.blend](../ArtSource/OrchardVillage.blend)를 열면 잔디밭, 집, 나무, 연못, 주민을 한 장면에서 확인할 수 있다. 같은 종류의 나무는 메시 데이터를 공유한다. 한 그루만 바꾸려면 해당 메시를 단일 사용자로 복제한다. 게임의 위치와 충돌, 행동은 언리얼의 [L_Orchard](../Content/SubProject/Town/Orchard/L_Orchard.umap)에서 관리한다. 기울어진 능선과 가림 효과는 게임의 카메라 머티리얼에서 적용된다. [섬 크기, 집 주소와 실내 사용법](Island.md)도 함께 확인한다.

[통합 가구 라이브러리](../ArtSource/Library/OrchardFurniture.blend)는 여덟 분류의 가구 48종을 미리보기와 함께 모은 사본이다. 게임용 원본은 각 오브젝트의 `SourceFile`로 찾는다. [전체 가구표](Gallery/FurnitureIndex.png)와 [재생성·검증 방법](FurnitureCatalog.md)도 참고한다.

## 원본 파일

| 블렌더 파일 | 구성 | UE 에셋 위치 |
| --- | --- | --- |
| [Residents](../ArtSource/Residents.blend) | 사람, 삼색고양이, 토끼, 우편 로봇, 꿀벌, 나비의 관절별 메시 | `/Game/SubProject/Player/Character`, `NPC/Character` |
| [Garden](../ArtSource/Garden.blend) | 사과나무 본체, 꽃나무, 전나무, 관목과 풀꽃 | `Object/Garden` |
| [Buildings](../ArtSource/Buildings.blend) | 푸른 지붕 집, 카페, 도토리 집, 벤치, 울타리, 우체통, 가로등, 이정표 | `Object/Building`, `Object/Furniture` |
| [Items](../ArtSource/Items.blend) | 사과, 물고기 3종, 낚싯대, 찌, 줄, 물결 | `Object/Collectible` |
| [Decoration](../ArtSource/Decoration.blend) | 한 칸 울타리, 꽃잎 의자, 흙길 연결부, 돌길, 나무 데크와 배치 눈금 | `Object/Furniture`, `Town/Decoration` |
| [Furniture](../ArtSource/Furniture.blend) | 꽃이불 침대, 편지 책상, 살구 소파 | `Object/Furniture`, `Player/UI/Icons` |
| [Catalog](../ArtSource/Catalog.blend) | [가구 도감](FurnitureCatalog.md) 추가 34종과 256×256 아이콘 | `Object/Furniture`, `Player/UI/Icons` |
| [Market](../ArtSource/Market.blend) | 가판대, 재료 6종, 작업대와 책장 등 가구 6종 | `Object/Building`, `Object/Collectible`, `Object/Furniture` |
| [Cafe](../ArtSource/Cafe.blend) | 야외 카페, 잔과 음료 | `Object/Building`, `Business/Cafe`, `Player/UI/Icons` |
| [Facades](../ArtSource/Facades.blend) | 주민용 지붕과 외벽 변형 4종, 업종 미정의 빈 점포 | `Object/Building` |
| [Rooms](../ArtSource/Rooms.blend) | 6×6, 8×8, 10×6 빈 실내, 계단과 촬영 배경 | `Object/Building/Interiors` |
| [Landscape](../ArtSource/Landscape.blend) | 잔디밭, 수련 연못, 모래사장과 바다, 수평선과 하늘 | `Town/Orchard/Scenery` |

![주민과 플레이어](Gallery/Residents.png)

왼쪽부터 플레이어 핍, 고양이 미소, 토끼 나리, 우편 로봇 토토, 꿀벌 보미, 나비 루미다. 보미와 루미는 겹눈이나 실제 구기 대신 눈과 입으로 표정을 보인다. 보미는 노란 줄무늬와 두 쌍의 날개, 루미는 말린 더듬이와 큰 무늬 날개로 구분한다.

캐릭터는 정적 메시 부품을 조립한 방식이다. `DA_Pip`, `DA_Miso`, `DA_Nari`, `DA_Toto`, `DA_Bomi`, `DA_Lumi`가 부품, 회전 중심, 크기, 비행 여부를 정의한다. 다른 외형을 쓰려면 레벨에서 NPC의 **Appearance → Look**을 바꾼다. `FTownPoseManager`가 걷기, 꼬리, 눈 깜박임, 고개 움직임, 날갯짓과 낚싯대 자세를 계산한다. 스켈레탈 리깅이나 애니메이션 시퀀스는 포함하지 않는다.

섬에 기본 배치한 것은 주택 여섯 채와 빈 점포, 연못, 나무와 주민이다. [집과 섬 꾸미기](Decoration.md)에서는 울타리, 의자, 가로등, 벤치, 이정표, 침대, 책상, 소파를 어디서든 사용할 수 있다. 기존 `SM_Fence`는 길이가 140cm여서 배치용으로 100cm짜리 `SM_Picket`을 별도로 만들었다.

![Blender 가구 모음](Gallery/CatalogStudio.png)

![새 가구의 실내 배치 예시](Gallery/CatalogHome.png)

![기존 건물과 가구 원본](Gallery/Buildings.png)
![정원과 나무](Gallery/Garden.png)

## 아트와 게임 규칙 연결

- `ArtSource/Icons`의 투명 PNG는 월드 아이템 메시에서 렌더링했다. `TownItems::Catalog()`의 아트 키가 `SM_이름`과 `T_이름`을 연결한다. 저장 데이터는 아트 경로와 별개의 항목 ID를 사용한다.
- 가구를 실내에 놓으면 미리보기와 배치된 가구 모두 `M_Interior`를 사용한다. 섬에서는 같은 메시의 기본 머티리얼을 사용한다. 회전 전 침대는 100×200cm, 책상과 소파는 200×100cm 이내이고 바닥 높이는 0이다.
- `M_Orchard`는 정점색을 읽는다. 고정 카메라의 월드 X 방향으로 1,400cm를 넘는 거리부터 정점을 아래로 굽힌다. 이동면은 평평하다. 먼 물체의 실제 충돌 위치와 렌더 위치에는 차이가 생길 수 있다.
- `M_OrchardCanopy`는 플레이어와 카메라 사이의 나뭇잎과 건물 일부분을 흐리게 지운다. 스프링암 길이 1,180cm, 피치 −27.5도, 높이 오프셋 46cm에 맞춰져 있다. 카메라를 바꾸면 `import_orchard.py` 안의 시야 마스크도 함께 확인한다.
- 사과나무의 열매 3개는 C++이 붙이는 별도 부품이다. 장식용 나무와 건물은 `ATownScenery.HalfSize`로 통행 범위를 정한다. 실내는 개별 레벨로 열리며 빈 점포에서는 [창업](Startup.md)할 수 있다. 방의 안쪽 크기는 장식 메시와 별도로 `ATownGrid`에서 계산한다.
- [효과음 모음](Gallery/Sounds.wav)은 직접 합성한 소리의 짧은 미리듣기다. 전체 17종의 44.1kHz 모노 WAV는 [ArtSource/Audio](../ArtSource/Audio)에 있다. `UTownFeedback`에서 불러오며 외부 음원 계정이 필요하지 않다.

## 다시 제작할 때

현재 프로젝트에는 완성한 UE 에셋이 들어 있다. 일반 플레이에는 다음 생성 과정을 실행할 필요가 없다. **생성 스크립트는 같은 이름의 원본과 에셋을 갱신한다.** 직접 수정한 파일은 따로 보관하고 새 에셋 이름이나 작업 사본을 사용한다.

1. 프로젝트 루트에서 Blender의 별도 백그라운드 프로세스로 `Tools/Art/build_items.py`, `render_items.py`, `build_residents.py`, `build_garden.py`, `build_houses.py`, `build_facades.py`, `build_land.py`, `build_rooms.py`, `build_decoration.py`, `build_furniture.py`, `build_market.py`, `build_catalog.py`를 각각 실행한다. 예를 들어 `blender --background --factory-startup --python-exit-code 1 --python Tools/Art/build_items.py`를 사용한다. 이 스크립트는 시작 시 장면을 초기화하므로 작업 중인 장면에서 실행하지 않는다. FBX 중간 파일은 `Intermediate/Orchard/Meshes`에 생긴다.
2. `python Tools/Art/make_sfx.py`로 소리를 다시 만든다. 표준 라이브러리만 사용한다.
3. UE 5.7 에디터 타깃을 빌드한 다음 아래 명령으로 임포트한다. `-ArtGroup=Residents`처럼 원본의 JSON 이름으로 한 묶음만 선택할 수 있다. 도감에 추가한 34종과 아이콘은 `-ArtGroup=Catalog`로 갱신한다. 침대·책상·소파와 해당 아이콘만 갱신할 때는 `-ArtGroup=Furniture`를, 의자·울타리·길과 기존 꾸미기 아이콘에는 `-ArtGroup=Decoration`을 쓴다. `M_Orchard`의 인스턴스 메시 사용 옵션도 켠다.
4. 캐릭터 데이터 에셋을 만들고, 필요할 때만 레벨을 생성한다. 레벨 스크립트는 기본적으로 기존 맵을 보호한다. 실내 맵을 먼저 만들고 섬을 생성한다. 실내 세 개를 모두 다시 만들 때만 `place_rooms.py`에 `-RebuildRoomMaps`를, 섬의 전체 배치를 재설정할 때만 `place_orchard.py`에 `-RebuildOrchardMap`을 추가한다.
5. 레벨 생성 시 기록되는 `ArtSource/Layout/Orchard.json`을 이용해 `build_village.py`를 별도의 블렌더 프로세스에서 실행하면 블렌더 장면과 `Village.png`, `Island.png`가 갱신된다. 언리얼에서 직접 옮긴 액터를 자동 역수입하지는 않는다.

```powershell
$editor = 'D:\EpicGames\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$project = "$PWD\SubProject.uproject"
$common = @('-unattended','-nop4','-nullrhi','-nosound','-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities')
& $editor $project @common "-ExecutePythonScript=$PWD\Tools\Art\import_orchard.py" '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False'
& $editor $project @common -run=pythonscript "-script=$PWD\Tools\Art\make_looks.py"
& $editor $project @common -run=pythonscript "-script=$PWD\Tools\Art\place_rooms.py"
& $editor $project @common -run=pythonscript "-script=$PWD\Tools\Art\place_orchard.py"
```

## 참고한 자료

[블렌더 캐릭터와 나무 제작 재생목록](https://www.youtube.com/playlist?list=PLCdTBDqOSy5ngezfpZi5L9QkEJRebVBjk)에서 부품 분리와 잎의 층을, [3D 로봇 영상](https://youtu.be/_M7Un8aZCys)에서 둥근 덩어리의 조합을, [섬 꾸미기 영상](https://youtu.be/4p33gnaOwRI)에서 길과 수목, 소품 배치를 참고했다. 주요 장면을 선별해 살펴봤고 모델과 정점색, 소리는 이 프로젝트용으로 제작했다.
