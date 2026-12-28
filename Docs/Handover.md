# 인수인계: 사과마을

2026-12-29 기준. Claude Code나 Codex의 새 채팅에서 이어받을 때 이 문서와 [AGENTS.md](../AGENTS.md)를 먼저 읽는다. 대화 기록이 없어도 이어서 작업할 수 있도록 결정, 구조, 확인 방법을 모았다.

## 새 채팅에 붙여 넣을 말

> 이 프로젝트는 UE 5.7로 만드는 마을 생활 게임이야. `AGENTS.md`와 `Docs/Handover.md`를 먼저 읽고, 관련된 기능 문서와 코드를 확인한 다음 이어서 작업해 줘. 내 저장 파일 `Saved/SaveGames`는 건드리지 말고, 주민 모델도 바꾸지 마. 이번에 할 일은: (여기에 적기)

## 지금 되는 것

| 단계 | 내용 | 문서 |
| --- | --- | --- |
| 기반 | 섬, 집 출입, 가구와 길 꾸미기, 낚시, 사과, 가방 | [Interaction](Interaction.md), [Island](Island.md), [Decoration](Decoration.md) |
| 1. 주민의 하루 | 시간 4구간, 일과, 성격 5종 대사, 친밀도, 초대, 잠자기 | [Residents](Residents.md) |
| 2. 상점과 제작 | 닢, 매일 바뀌는 가판대, 3×3 제작대, 재료 줍기 | [Market](Market.md) |
| 3. 카페 알바 | 몽글 카페에서 음료를 만들어 품삯 받기, 버튼으로 시작 | [Cafe](Cafe.md) |
| 4. 창업과 직원 | 카페, 빵집, 잡화점 창업, 클릭으로 장사, 친밀도별 계약 | [Startup](Startup.md) |
| 5. 매니저와 시설 | 미어캣 매니저(창업, 꾸미기, 대출), 가게 이름 입력, 박물관 기증, 옷가게와 동사무소 | [Services](Services.md) |
| 6. 가구 도감 | **G**로 57종과 9개 분류 열람, 첫 획득 시 공개, 최근 발견 이동, 재주문과 배치, 새 모델 34종 | [도감](FurnitureCatalog.md), [전체 목록](FurnitureList.md) |
| 7. 박물관 전시방 | 과일관, 물고기관, 화석관(각 24×24), 물고기 20종(연못 14, 바다 6)과 화석 16종 기증, 인형과 전시 소품 | [Services](Services.md), [모델](MuseumModels.md), [물고기와 화석](FishFossilModels.md) |
| 8. 스마트폰과 창고 | **P** 스마트폰, 과일·물고기·화석·재료까지 담는 도감, 집 창고, 실내에서 가방과 창고 함께 쓰기 | [스마트폰](Phone.md) |

## 준현이 정한 것

- 아침, 오후, 저녁, 밤이 각각 실제 1시간이고 잠을 자면 건너뛴다.
- 성격 5종(게으름, 성실, 수다, 까칠, 소심)은 틀이고 주민은 계속 늘어난다. 주민 디자인은 준현이 직접 바꾼다.
- 친밀도는 대화, 집 초대, 직원 계약 조건에 영향을 준다. 100 가운데 80쯤이면 친구로서 도와준다.
- 장사는 F가 아니라 화면의 버튼을 눌러 시작한다. 메뉴와 직원을 관리하고 주인도 직접 일할 수 있다.
- 업종은 기본 메뉴와 함께 "이런 건 어때?"에 자유롭게 적은 생각을 AI 제안서로 만들어 준다. 너굴 같은 역할의 NPC가 맡는다. **아직 만들지 않았다.**
- 자유도를 아주 높게 한다. "이것도 돼?" 싶은 상호작용을 많이 넣는다.
- 멀티플레이는 고민 중이다. 네트워크 기능은 만들지 않되, 개인 상태를 플레이어 컴포넌트에 두어 나중을 막지 않는다.
- 창업, 마을 꾸미기, 집 대출금처럼 플레이어가 결정할 일은 미어캣 매니저 한 명에게 맡긴다. BP 액터이면서 매니저다.
- 박물관은 비버, 옷가게는 스탠다드 푸들, 동사무소는 샴고양이가 맡는다. **옷가게와 동사무소에서 할 일은 아직 정하지 않았다.**
- 박물관은 동물의 숲 박물관을 참고한다. 중앙 방 크기는 그대로 두고 왼쪽, 오른쪽, 위쪽에 24×24 방을 둔다.
- 전투, 벌점, 강제 상환은 없다.

## 확인받지 않은 기본값

돈 이름 "닢"과 시작 금액 500, 이사 선물 9종의 수량과 직접 수령 방식, 가구 분류와 가격, 주민별 성격 배정, 초대 전에 잠긴 집, 카페와 가게의 값, 계약금과 급료, 직원 두 명 제한, 집 대출금 10,000닢, 새 NPC 이름(두리, 버들, 보글, 샤미)과 옷차림, 건물 위치, 화석 종류와 줍는 방식, 전시 소품 9종의 이름과 가격, 공룡 뼈가 나타나는 조건. 준현이 바꾸자고 하면 바꾼다.

## 구조에서 꼭 지킬 것

- 컴포넌트 하나에 기능 하나. 컴포넌트끼리 참조하거나 구독하지 않고 서브시스템이 순서를 정한다.
- 행동은 GAS Ability로 만들고 플레이어와 주민이 같은 것을 쓴다. ASC는 캐릭터마다 하나다.
- `Core`는 Player, NPC, Object의 구체 클래스를 모른다. Public과 Private의 폴더를 맞춘다.
- 모든 화면은 `ATownHUD`가 캔버스에 그린다. 버튼 이름은 `ATownController::ClickBag`이 앞 글자로 나눠 보낸다. `Shop`, `Craft`, `Cafe`, `Biz`, `Svc`를 이미 쓴다. 가구 도감은 `Catalog`, 스마트폰과 창고는 `Phone`으로 시작하는 이름을 쓴다. 새 섬은 0/57로 시작한다. 초반 가구가 필요한 테스트에서는 `OfferFurniture(Player)`로 이사 선물을 수령한다.
- 주민을 옮길 때는 `UTownRoutineSubsystem`만 쓴다. 섬에서는 `Send`, `SendTo`, 가게 안팎은 `StepIn`, `StepOut`이다. `StepIn`으로 데려온 주민은 반드시 `StepOut`으로 돌려보낸다.
- 새 대사 주제는 `TownDialogue.h`의 `TownTopics`와 `TownResidentTest.cpp`의 목록 두 곳에도 추가한다. 대사는 48자 이하이고 다섯 성격 모두 필요하다.
- 저장은 `Town/Save/TownOrchardSave`, 현재 버전은 `UTownOrchardSave::CurrentVersion`이다. 대출금과 박물관이 8, 가구 도감이 9, 창고와 수집품 기록이 10이다. 필드를 더하면 버전을 올리고 `Capture`, `Restore`, `Start`, `Deinitialize`와 검증을 모두 고친다. 테스트의 버전 숫자도 바꾼다. 아이템, 주민, 현관 주소, 업종과 물건 ID는 저장에 남으므로 이름을 바꾸지 않는다.
- 코드 주석은 영어, 화면 문구는 한국어, 들여쓰기는 공백 네 칸이다.

## 빌드와 확인

언리얼 에디터를 닫고 프로젝트 폴더의 PowerShell에서 실행한다. 엔진 위치가 다르면 `-Engine`으로 알려 준다.

```powershell
powershell -ExecutionPolicy Bypass -File Tools\Dev\build.ps1
```

```powershell
powershell -ExecutionPolicy Bypass -File Tools\Dev\test.ps1 SubProject
```

```powershell
powershell -ExecutionPolicy Bypass -File Tools\Dev\gallery.ps1 Town.StartupGallery Look1
```

- 자동 테스트는 묶음을 나눠 `-Log 이름`을 다르게 주면 동시에 돌릴 수 있다.
- `build.ps1 -Game`은 게임 타깃을 빌드한다.
- 갤러리 명령은 `Town.PhoneGallery`, `Town.MuseumGallery`, `Town.CatalogGallery`, `Town.ServiceGallery`, `Town.StartupGallery`, `Town.CafeGallery`, `Town.MarketGallery`, `Town.DayGallery`, `Town.DecorGallery`, `Town.Gallery`다. 결과는 `Saved/DecorQA/<이름>`에 나온다.
- 화면 검증에는 `-TownNoSave`와 별도 `-UserDir`을 쓴다. 실제 저장 `Saved/SaveGames/Orchard_Editor.sav`는 읽기만 한다. 디스크 저장 확인에는 [도감 검사](../Tools/Dev/check_catalog.ps1)처럼 별도 폴더의 사본에 `-TownTestProfile`을 쓴다.
- 언리얼을 여러 개 동시에 띄우면 첫 화면에서 몇 분 멈출 수 있다. 저장 파일 확인은 하나씩 한다.
- 대사 반영은 [Residents](Residents.md), 모델 임포트는 [OrchardArt](OrchardArt.md)의 명령을 쓴다. `place_rooms.py`와 `place_orchard.py`의 `-Rebuild…` 옵션은 손으로 고친 맵을 지우므로 쓰지 않는다.

## 마지막 확인 결과

- 2026-12-29 개발 일지 7편([영상](Video/07_Museum.mp4), [썸네일](Video/Thumbnails/07_Museum.jpg), [대표 이미지](Video/Covers/Feed07.jpg)): `Tools/Dev/reel.ps1`이 `Town.Reel`로 게임을 초당 30장씩 녹화한다. `-Clips "sea0 fossil"`처럼 일부 장면만 다시 찍을 수 있다. 장면 순서와 자막은 `Docs/Video/source/plan.js`의 `ep7`이다. 편집은 `Docs/Video/source`를 저장소 밖에 복사해 `compose.js`, `audio.py`, `encode.py` 순서로 돌린다. 녹화한 게임에는 `-TownNoSave`를 썼고 저장 버전은 그대로다.

- 2026-12-29 물고기 17종, 공룡 머리뼈 8종, 골격 모형 6종, 바다낚시([물고기와 화석](FishFossilModels.md)): 에디터와 게임 빌드 성공, 자동 테스트 31개 통과(`Harvest.SeaPIE` 추가), `Town.MuseumGallery`로 전시실, 기증, 도감, 가방, 바다낚시 화면 확인. 저장 버전은 10 그대로다. 큰 공룡 뼈는 이제 화석 16종을 모두 기증해야 선다. 패키징과 손으로 해 본 느낌은 확인하지 않았다.

- 2026-12-29 스마트폰, 도감 확장, 창고([스마트폰](Phone.md)): 저장 버전 10. 에디터와 게임 빌드 성공, 자동 테스트 30개 통과, `Town.PhoneGallery`, `Town.CatalogGallery`, `Town.DecorGallery`, `Town.RoomGallery`로 화면 확인. 패키징과 손으로 해 본 느낌은 확인하지 않았다.

- 2026-12-29 나무 과일 5종([모델과 배치](FruitModels.md)): 에디터와 게임 빌드 성공, 자동 테스트 28개 통과, `Town.FruitGallery`로 나무와 과일관 확인. 저장 버전은 9 그대로다.

- 2026-12-28 박물관 확장: `D:\git\AppleTown`에서 에디터와 게임 타깃 빌드 성공, 전체 자동 테스트 28개와 에셋 검사 통과. `Town.MuseumGallery`로 방 세 곳, 통로, 기증, 꾸미기, 도감 화면을 확인했다. 저장 버전은 9 그대로다. 성능 측정, 패키징, 손으로 해 본 느낌은 확인하지 않았다. 아래의 Windows 실행본에는 박물관 확장이 들어 있지 않다.
- 여러 화면 파일이 같은 이름의 상수를 가지면 묶음 컴파일에서 충돌한다. 함께 쓰는 색과 `Money`는 `Player/UI/TownCanvas.h`에 둔다.

- 2026-12-28 도감과 최근 발견 버튼을 적용한 뒤 UE 5.7 Editor와 Windows Development 빌드가 성공했다. 전체 자동 테스트 26개가 통과했다. [검증 내역과 남은 범위](FurnitureCatalog.md)와 [Claude 협업 안내](../CLAUDE.md)를 참고한다.
- 새 섬과 v1·2·3·4·5·7의 별도 사본을 v9로 자동 저장하고 다시 열었다. v6와 v8의 이전 데이터는 PIE에서 만들어 검사했다.

- 2026-12-27: 에디터와 게임 타깃 빌드 성공. 자동 테스트 26개 통과(가구 도감 3개 포함). `Town.ServiceGallery`로 화면 확인.
- 버전 1과 2 저장 파일의 사본을 열고 다시 저장했다. 준현의 실제 저장은 사본만 열어 보았고 원본은 그대로다.
- 한글 이름은 완성된 글자를 입력 칸에 넣어 확인했다. 키보드로 자음과 모음을 조합하는 과정, 손으로 해 본 느낌, 소리는 확인하지 않았다.
- [Windows 개발용 실행본](../Builds/Orchard/Windows/SubProject.exe)은 가구 도감과 5단계 시설을 포함한다. [시작하기](../Builds/Orchard/Windows/시작하기.txt)도 함께 갱신했다.
- 작업 폴더는 git 저장소인 `D:\git\AppleTown`이다. 이전 폴더 `D:\Unreal Project\SubProject`는 원본으로 보관한다. 시설 작업 직전 사본은 `Saved/Backups/before-manager-20261227`, 도감 작업 전 사본은 `Saved/Backups/before-furniture-catalog-20261227`에 있다.

## 다음에 할 만한 일

1. "이런 건 어때?" AI 제안서. 먼저 어떤 AI 서비스를 쓸지, 비용을 누가 낼지, 키를 어디에 둘지 준현에게 묻는다. 게임 안에 키를 넣지 않는다. 결과는 `FTownTrade`와 같은 모양으로 검증한 뒤에만 가게로 만든다.
2. 옷가게와 동사무소에서 할 일. 준현이 정하면 `ETownService`에 역할을 더한다.
3. 직원의 농땡이와 작은 사건, 업종별 가게 꾸미기.
4. 화석관의 빈 전시대 4개와 과일관의 빈 전시대 6개를 채울 종류 늘리기.
