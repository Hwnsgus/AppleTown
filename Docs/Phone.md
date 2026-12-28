# 스마트폰, 도감, 집 창고

2026-12-29 · 저장 버전 10 · [전체 인수인계](Handover.md)

![스마트폰](Gallery/Phone.png)

## 쓰는 법

- **P** 또는 왼쪽 아래 작은 폰을 누른다. **P**는 닫기, **Esc**는 한 단계 뒤로다. **I** 가방, **G** 도감, **B** 꾸미기 단축키는 그대로다.
- 앱은 도감, 가방, 창고, 꾸미기, 이사 선물이다. 이사 선물은 받을 것이 남았을 때만 보인다.
- 도감은 가구, 과일, 물고기, 화석, 재료로 나뉜다. 한 번이라도 얻으면 계속 남는다. 노란 점은 박물관에 기증한 것이다.
- 창고는 모두 합쳐 600개를 담는다. 어디서나 볼 수 있고, 넣고 꺼내기는 우리 집 안에서만 된다. 한 번 누르면 고르고 한 번 더 누르면 묶음째 옮긴다. 낚싯대는 넣을 수 없다.
- 실내를 꾸밀 때는 가방과 창고의 가구를 함께 쓴다. 같은 가구는 가방에서 먼저 나간다. 회수하면 가방으로 들어가고, 가방이 꽉 찼으면 창고로 간다. 섬을 꾸밀 때와 물건을 팔 때는 가방만 쓴다.

![창고](Gallery/PhoneStorage.png)

## 코드

| 맡은 일 | 파일 |
| --- | --- |
| 창고에 든 물건 | `Core/Inventory/TownStorageComponent` |
| 가방과 창고 사이 옮기기, 집 확인 | `Town/Housing/TownStorageSubsystem` |
| 폰의 상태와 버튼 | `Player/Phone/TownPhoneView` |
| 폰과 창고 화면 | `Player/UI/TownPhoneHUD.cpp` |
| 도감의 장과 수집품 칸 | `Player/Catalog/TownCatalogView`, `Player/UI/TownCatalogHUD.cpp`의 `DrawFinds` |
| 실내에서 창고까지 쓰기 | `Town/Decoration/TownDecorationSubsystem`의 `Stored`, `Available`, `CanTake` |

새 앱은 `ETownPhoneApp`에 더하고 이름, 그림(`AppArt`), `Launch`를 채운다. 그림 원본은 `ArtSource/Phone/*.svg`이고 PNG로 바꿔 `ArtSource/Icons`에 둔 뒤 `import_orchard.py -ArtGroup=Phone`으로 가져온다.

## 저장

- `Storage`는 창고, `DiscoveredFinds`는 가구가 아닌 물건의 발견 기록이다. 잘못된 값이 섞이면 아무것도 바꾸지 않고 거부한다.
- v9 이하의 저장은 가방과 박물관에 있는 물건을 발견한 것으로 친다. 이미 팔아서 남지 않은 물건은 다시 얻을 때 열린다.

## 확인

`SubProject.Phone.Storage`, `SubProject.Phone.RoutePIE`가 규칙, 옮기기, 실내 배치, 저장을 검사한다. 화면은 `Tools\Dev\gallery.ps1 Town.PhoneGallery Look`으로 찍는다.
