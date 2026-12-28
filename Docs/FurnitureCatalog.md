# 사과마을 가구 도감

2026-12-28 기준 · UE 5.7 · 저장 v10 · [전체 인수인계](Handover.md) · [57종 사진과 조합표](FurnitureList.md)

> 박물관 확장으로 **인형과 전시** 9종(49~57번)이 더해져 지금은 57종, 9개 분류다. 아래의 48종 검증 기록, 가구표 그림, 통합 Blender 파일은 추가 전 기준이다. 새 9종의 원본은 [Museum.blend](../ArtSource/Museum.blend)에 있다.

[48종을 한 장으로 보기](Gallery/FurnitureIndex.png) · [통합 Blender 파일](../ArtSource/Library/OrchardFurniture.blend) · [새 가구 34종 원본](../ArtSource/Catalog.blend)

## 바로 확인하기

1. [Windows 개발용 게임](../Builds/Orchard/Windows/SubProject.exe) 또는 에디터의 `L_Orchard`에서 **P → 도감**을 누른다. **G**는 바로 여는 단축키다. 가구는 골격 모형 6종을 더해 모두 91종이다. 위쪽 책갈피로 과일, 물고기, 화석, 재료를 본다([스마트폰](Phone.md)).
2. 새 섬에는 모든 칸이 **?**로 보인다. **P → 이사 선물 받기**를 누르면 울타리, 꽃잎 의자, 가로등, 벤치, 이정표, 침대, 책상, 소파와 작업대가 들어온다. 가방에 자리가 부족하면 나머지를 나중에 받을 수 있다. 방 레벨만 에디터에서 직접 열어 보는 미리보기에서는 테스트 가구를 바로 지급한다.
3. 전체 가구는 한 쪽에 12개씩 네 쪽이다. **이전·다음**이나 마우스 휠로 넘긴다. 왼쪽에서 종류를 고르면 6개를 한 번에 볼 수 있다. 번호와 위치는 획득 순서에 따라 바뀌지 않는다. 종류 이름 옆 숫자는 발견한 종류 수이고, 아이콘 위 숫자는 지금 가방에 든 개수다.
4. 새 가구를 얻으면 **최근 발견**으로 해당 분류와 칸에 바로 갈 수 있다. 이 버튼은 이번 실행에서 처음 발견한 가구 중 가장 최근 항목을 가리킨다. 이미 등록한 물건을 또 얻어도 바뀌지 않는다.
5. 가방에 하나라도 있으면 **배치하기**로 집과 섬의 [꾸미기](Decoration.md)에 들어간다. **R**로 돌려 왼쪽 클릭으로 확정하고, 우클릭으로 회수한다. 마지막 하나를 팔거나 배치해도 도감은 열린 채로 남는다.
6. 발견한 물건은 **재주문 → 주문 확정**으로 한 개를 곧바로 가방에 넣는다. 가격은 가판대의 한 개 가격이다. 취소, 잔액 부족, 가방 공간 부족이면 결제하지 않는다. 재주문은 가판대 당일 재고를 차감하지 않는다. **G**로 닫으면 원래 보던 가방 또는 꾸미기 화면으로 돌아간다.

[첫 화면](Gallery/CatalogEmpty.png) · [선물 수령](Gallery/CatalogGifts.png) · [재주문 확인](Gallery/CatalogConfirm.png) · [마지막 한 개 설치 후](Gallery/CatalogPlaced.png)

| 파도 긴의자를 얻기 전 | 획득 직후 같은 칸 |
| --- | --- |
| ![미발견 15번](Gallery/CatalogBefore.png) | ![발견 15번](Gallery/CatalogAfter.png) |

## 획득과 제작

- 기존 14종에 새 모델 34종을 더했다. **의자와 소파, 침대와 탁자, 수납과 작업, 조명과 장식, 주방과 카페, 욕실과 생활, 음악과 취미, 정원과 마을** 여덟 분류에 각 여섯 종이다. 분류는 검색에 쓰며 실내외 제한은 없다.
- [참고 영상의 가판대 장면](https://www.youtube.com/watch?v=x16SrNAZtM8&t=130s), [수집과 카탈로그](https://www.youtube.com/watch?v=x16SrNAZtM8&t=283s), [해변 가구](https://www.youtube.com/watch?v=x16SrNAZtM8&t=319s)를 참고했다. 회전 진열, 첫 획득 후 재주문과 해변·취미 가구 아이디어를 반영했다. 영상은 수집 방법을 소개한다. 수량, 분류, 명칭, 모델과 가격은 이 프로젝트의 시안이다.
- [가판대와 제작](Market.md)에서 새 종류를 얻는다. 튼튼 작업대는 상시 품목이며 다른 47종은 12일 한 주기에 4종씩 진열한다. 마지막 날의 남는 한 자리는 첫날 품목으로 채운다. 가판대에 진열된 상품과 제작 예시를 미리 볼 수 있다. **제작법 구입, 재료 배치, 미리보기만으로 가구 도감은 열리지 않는다.**
- 예를 들어 튼튼 작업대를 배치하고 가까이에서 **F**를 누른 뒤, 맨 위에 들꽃 3개, 가운데에 나뭇가지 3개, 아래에 돌멩이 3개를 놓아 **금귤 화분**을 만든다. 완성품이 가방에 들어갈 때 **정원과 마을 48번**이 열린다. [작업대](Gallery/CatalogRecipe.png) · [등록 직후](Gallery/CatalogCrafted.png)
- [주방과 카페](Gallery/CatalogKitchen.png) · [음악과 취미](Gallery/CatalogHobby.png) · [섬 배치](Gallery/CatalogGardenEdit.png) · [집 배치](Gallery/CatalogHome.png) · [수집 완료 예시](Gallery/CatalogComplete.png). 캡처는 별도 시험 프로필에서 만들었다. 화면 검사의 48종 완성은 가방에 테스트 물품을 넣어 확인한 장면이다.

## 코드와 책임

아래 경로는 `Source/SubProject` 안의 `Public`과 `Private`을 기준으로 읽는다.

| 대상 | 책임과 확인할 파일 |
| --- | --- |
| 같은 물건을 가리키는 ID | [TownItems](../Source/SubProject/Private/Core/Inventory/TownItems.cpp)의 `FTownItemSpec`에 크기, 가격, 아트 키, 분류를 모은다. `TownItems::Furniture()`의 순서가 전체 도감 번호다. 종류별 목록도 같은 순서를 따른다. |
| 가방 | [TownInventoryComponent](../Source/SubProject/Private/Core/Inventory/TownInventoryComponent.cpp)가 `TryAdd`와 `TryExchange` 성공 시에만 `OnReceived`를 알린다. 정렬, 이동, 제거와 복원으로 새 획득을 만들지 않는다. |
| 도감 | [TownFurnitureBookComponent](../Source/SubProject/Private/Player/Catalog/TownFurnitureBookComponent.cpp)는 플레이어가 처음 얻은 가구 ID를 기록한다. `Knows`, `Count`, `Snapshot`, `Restore`를 제공한다. 수량과 결제 상태는 별도 소유자가 관리한다. |
| 획득 연결 | [TownFurnitureDiscoverySubsystem](../Source/SubProject/Private/Player/Catalog/TownFurnitureDiscoverySubsystem.cpp)이 플레이어 생명주기에 맞춰 가방 알림을 연결하고 해제한다. 재등록은 중복을 만들지 않으며 NPC가 받은 가구는 플레이어 기록에 들어가지 않는다. |
| UI와 입력 | [TownCatalogView](../Source/SubProject/Private/Player/Catalog/TownCatalogView.cpp)가 로컬 플레이어별 선택, 페이지, 주문 확인을 맡는다. [TownCatalogHUD](../Source/SubProject/Private/Player/UI/TownCatalogHUD.cpp)가 그리며 `ATownController`가 `Catalog` 계열 버튼을 전달한다. 도감이 열리면 이동과 F, 밑 화면의 배치가 잠시 멈춘다. |
| 구매와 제작 | [TownShopSubsystem](../Source/SubProject/Private/Town/Shop/TownShopSubsystem.cpp)이 구매, 재주문 검사와 실패 시 환불을 맡는다. 조합은 [TownRecipes](../Source/SubProject/Private/Core/Crafting/TownRecipes.cpp)에 있다. 제작은 기존 GAS 동작을 사용한다. 도감 열람은 로컬 UI라 별도 능력을 부여하지 않는다. |
| 배치 | `UTownDecorator`가 가방의 슬롯으로 꾸미기를 시작하거나 도구를 바꾼다. 실제 설치·회전·회수, 공간 검증, 집별 배치는 `UTownDecorationSubsystem`이 담당한다. |

## 저장과 호환

[저장 조율자](../Source/SubProject/Private/Town/Save/TownOrchardSave.cpp)의 현재 쓰기 버전은 **10**이다. 가구가 아닌 물건의 발견 기록은 `DiscoveredFinds`에 따로 둔다. 버전 8의 대출·박물관 필드도 함께 유지한다.

- `DiscoveredFurniture`는 중복 없는 가구 ID 배열이며 도감 번호 순으로 저장한다. 인벤토리 개수, 메시 경로, 최신 바로가기, 선택한 페이지를 이 배열에 넣지 않는다. 중복 ID나 비가구 ID가 섞이면 적용 전에 거부한다.
- v1~8은 가방, 섬과 모든 집의 배치, 기존 이사 선물 수령 기록을 합쳐 복원한다. **옛 버전에서 이미 팔아 버려 어느 기록에도 남지 않은 가구**는 다음에 얻을 때 열린다. 이전 섬에서 못 받은 이사 선물은 불러올 때 이어 지급한다.
- `FTownShopRecord::Display`에 당일 가구 ID를 보존한다. v5~8은 기존 13종으로 그날 진열을 재현해 줄별 판매량과 맞춘다. 다음 날부터 확장된 가구 목록을 쓴다.
- 테스트는 별도 `-UserDir`에서 실행한다. 원본 플레이 파일은 `Saved/SaveGames/Orchard_Editor.sav`이며 게임과 에디터의 저장 슬롯은 서로 다르다.

## Blender와 언리얼

**작업자가 먼저 열 파일**은 [OrchardFurniture.blend](../ArtSource/Library/OrchardFurniture.blend)다. 기존 14종과 신규 34종을 프로젝트의 여덟 분류에 맞춰 로컬 에셋으로 모았다. 한 열에 한 종류의 가구 여섯 개가 있다. 아웃라이너의 컬렉션 이름은 도감 메뉴와 같다.

- 각 오브젝트에는 썸네일과 한글 검색 태그, `ItemID`, `NameKO`, `Number`, `Tiles`, `Price`, `SourceFile`이 있다. Asset Browser에서 현재 파일을 선택해 쓸 수 있다. 다른 파일에서도 같은 분류로 불러오려면 [Library 폴더](../ArtSource/Library)를 에셋 라이브러리로 지정할 수 있다. 분류 정의는 [blender_assets.cats.txt](../ArtSource/Library/blender_assets.cats.txt)에 있다. 개인 Blender 환경설정은 변경하지 않았다.
- 통합 파일은 [build_furniture_library.py](../Tools/Art/build_furniture_library.py)가 게임 항목과 원본들을 읽어 만드는 작업용 사본이다. 실제 모델 수정은 `SourceFile`에 적힌 원본과 생성 스크립트, UE 임포트에 반영한다. 통합 파일 재생성은 기존 통합 파일을 갱신한다.

![신규 가구](Gallery/CatalogStudio.png)

- [Catalog.blend](../ArtSource/Catalog.blend)는 신규 34종을 7개 제작용 컬렉션으로 나눈 원본이다. 제작용 묶음은 게임의 8개 분류와 독립적이다. [Catalog.json](../ArtSource/Catalog.json)에 모델별 크기와 삼각형 수, [Icons](../ArtSource/Icons)에 투명 PNG가 있다. 원본은 로컬 Blender 5.3.1의 별도 백그라운드 프로세스로 제작했다.
- UE에는 [가구 메시](../Content/SubProject/Object/Furniture) `SM_*` 34개와 [아이콘](../Content/SubProject/Player/UI/Icons) `T_*` 34개를 추가했다. 기존 튼튼 작업대도 바이스가 두 칸을 벗어나지 않게 수정하고 메시와 아이콘을 다시 가져왔다.
- [build_catalog.py](../Tools/Art/build_catalog.py)에서 `catalog_parts.py`와 `catalog_home`, `catalog_lights`, `catalog_kitchen`, `catalog_bath`, `catalog_hobby`의 모델을 조합한다. 게임 실행에 Blender가 필요하지 않다.
- 다음 명령은 **원본을 다시 만들 때만** 사용한다. 기존 동명 파일을 갱신하므로 손으로 고친 사본을 보존한다. `-ArtGroup=Catalog`로 대상 묶음만 갱신하며 마을이나 실내 맵을 재생성하지 않는다.

```powershell
$blender = 'C:\Program Files (x86)\Steam\steamapps\common\Blender\blender.exe'
& $blender --background --factory-startup --python-exit-code 1 --python Tools/Art/build_catalog.py
& $blender --background --factory-startup --python-exit-code 1 --python Tools/Art/check_assets.py
$editor = 'D:\EpicGames\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
& $editor "$PWD/SubProject.uproject" -unattended -nop4 -nullrhi -nosound '-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities' "-ExecutePythonScript=$PWD/Tools/Art/import_orchard.py" '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False' '-ArtGroup=Catalog'
```

[전체 가구표](Gallery/FurnitureIndex.png)는 [렌더 스크립트](../Tools/Art/render_furniture_index.py)가 통합 파일의 3D 모델과 게임 데이터를 읽어 만든다. 다음 명령은 순서대로 통합 파일을 만들고, 다시 열어 검사하고, 한 장짜리 표를 렌더링한다. 표는 Windows 맑은 고딕을 사용한다. 다른 PC에서는 환경 변수 `TOWN_KOREAN_FONT`에 설치된 한글 폰트의 파일 경로를 지정할 수 있다.

```powershell
& $blender --background --factory-startup --python-exit-code 1 --python Tools/Art/build_furniture_library.py
& $blender --background --factory-startup --python-exit-code 1 --python Tools/Art/build_furniture_library.py -- --check-only
& $blender --background --factory-startup --python-exit-code 1 --python Tools/Art/render_furniture_index.py
```

## 2026-12-28 검증 결과

| 확인 항목 | 결과 | 확인 위치 |
| --- | --- | --- |
| UE 5.7 Editor와 Windows Development | 빌드 성공. 쿠킹 오류 0, 경고 0. 실행 폴더와 검증본의 패키지 파일 49개 해시 일치 | `Saved/Logs/CatalogEditor.txt`, `BuildCatalog_Windows.txt` |
| 컴포넌트와 PIE | 자동 테스트 26개 통과. 도감 3개, 섬과 실내 가구, 거래와 제작, 주민·시설 등 포함 | `Saved/Logs/CatalogFinalTests.log` |
| 실제 HUD 클릭과 제작 | 1280×720과 1920×1080 모두 통과. 선물, ? → 그림, 탭과 쪽 이동, 주문 취소·확정, 배치, 제작 4쪽, 최근 발견 확인 | `Saved/DecorQA/CatalogQA_20261228_003228_661`, `CatalogQA_20261228_002908_633` |
| 저장과 재실행 | 새 섬과 v1·2·3·4·5·7 저장 사본을 각각 두 번 실행했다. 마지막 금귤 화분을 가방에서 제거한 뒤 v9에서도 등록 상태가 남았다. v6·8은 PIE에서 데이터로 구성해 검사했다. | 위 1280×720 검사 폴더의 `Fresh_*`, `Legacy*_*.log`, `SubProject.Catalog.RoutePIE` |
| 집과 섬의 독립 저장 | v1 사본으로 내 집, 미소네, 나리네에 가구를 놓고 재실행했다. 미소네만 회수한 뒤 세 번째 실행에서 빈 방과 나머지 배치를 확인했다. 가판대, 섬, 방 화면 검사도 통과했다. | `Saved/Logs/CatalogHouseA*.log`, `CatalogCheck*A.log` |
| 아트 | 원본 메시 198개, 소리 파일 17개와 아이콘 83개 검사. 신규 메시와 아이콘 68개, 수정된 작업대 2개 임포트. 통합 Blender 파일 48개 모델과 미리보기, 분류 8개를 다시 열어 확인 | `Saved/Logs/Catalog_check_assets.txt`, `CatalogImport.log`, `WorkbenchImport.log`, `Catalog_build_furniture_library.txt` |

검증용 자동 입력은 실제 HUD 버튼 좌표와 배치 마우스 좌표를 사용했다. 사용자가 직접 느끼는 조작감과 소리는 별도 확인하지 않았다. Blender 실시간 연결은 로컬 애드온의 프로토콜이 맞지 않아 응답하지 않았다. 설치된 Blender 5.3.1을 독립 실행했고 사용자의 활성 장면과 애드온은 바꾸지 않았다.

## 재현과 다음 작업

프로젝트 루트에서 [빌드 절차](Handover.md)를 사용한다. [자동 검사](../Source/SubProject/Private/Tests/TownCatalogTest.cpp)와 [화면 재현](../Source/SubProject/Private/Tests/TownCatalogGallery.cpp), [디스크 저장 검사](../Source/SubProject/Private/Tests/TownCatalogSaveTest.cpp)는 별도 경로로 동작한다.

```powershell
.\Tools\Dev\build.ps1
.\Tools\Dev\test.ps1 SubProject
.\Tools\Dev\gallery.ps1 Town.CatalogGallery CatalogPreview
.\Tools\Dev\check_catalog.ps1
```

[check_catalog.ps1](../Tools/Dev/check_catalog.ps1)은 현재 패키징된 Windows Development 게임을 사용한다. 결과는 `Saved/DecorQA/CatalogQA_날짜_시각` 아래에 있다. `Book/Saved/TownGallery`는 도감, `Make/Saved/TownGallery`는 작업대 화면이다. `-Stage`는 검증 단계의 실행본을 쓴다. `-LegacySave`에는 v1~8 게임 파일 경로를 주면 복사본에 대해서만 검사한다. 이 검사는 가방에 금귤 화분을 한 번 넣을 자리가 있는 테스트 사본을 전제로 한다.

- **완료** · 도감 기본 기능, 최근 발견 이동, 재주문, 제작 페이지, 섬·집 배치, 저장 버전 전환과 아트 임포트.
- **범위** · 초승달 침대는 기존 잠자기 흐름, 조명 3종은 점등 흐름에 연결했다. 제작대는 기존 튼튼 작업대를 쓴다. 커피차, 재봉 작업대, 전자건반 등은 배치용 가구다. 가전 작동, 악기 연주, 가구별 색상 교체는 구현 범위에 포함하지 않았다.
- **추가할 때** · `TownItems`의 고유 ID와 항목을 기존 가구 뒤에 추가하고, 아트 키·분류·가격·크기와 `TownRecipes`의 중복 없는 조합을 맞춘다. `TownCatalogTest`의 수량, 마지막 카드와 작업대 페이지를 검사하는 `TownCatalogGallery`, 이 문서와 [목록](FurnitureList.md)을 함께 갱신한다. 구성에 영향을 주는 데이터 변경은 `TownOrchardSave` 호환도 확인한다.
