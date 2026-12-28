# 사과마을에서 놀기

프로젝트를 열고 Play를 누르면 `/Game/SubProject/Town/Orchard/L_Orchard`의 광장에서 시작한다. 빨간 모자를 쓴 캐릭터가 플레이어다. 왼쪽의 고양이 미소와 대화하거나, 사과나무와 오른쪽 수련 연못으로 바로 가도 된다.

![시작 지점과 수련 연못](Gallery/Orchard.png)

[섬 배치도와 실내 레벨 안내](Island.md)에 전체 120×96칸, 꾸미기 영역 80×64칸과 각 집의 위치를 정리했다. 왼쪽 앞 청록 지붕은 내 집, 오른쪽 앞 주황 지붕은 빈 점포다. 현관에서 F로 들어간다. 실내 아래쪽 계단의 화살표까지 걸어가서 F를 누르면 같은 건물 앞으로 돌아온다.

## 조작

| 입력 | 동작 |
| --- | --- |
| WASD | 화면 기준으로 걷는다. 걸으면 대화나 진행 중인 낚시를 중단한다. |
| F | 가까운 대상에 표시된 행동을 한 단계 진행하거나 문을 통해 이동한다. 누르고 있어도 한 번만 처리한다. |
| I 또는 왼쪽 아래 가방 버튼 | 가방을 열거나 닫는다. 가방을 열면 이동과 F 입력이 멈춘다. |
| B 또는 꾸미기 버튼 | [집과 섬에 가구를 놓고, 섬에 길을 깐다](Decoration.md). 한 번 더 누르면 원래 시점으로 돌아온다. 편집 중에는 WASD로 카메라가 이동한다. |
| 왼쪽 클릭 | 가방에서 아이템, 버튼, 옮길 칸을 선택한다. |
| 마우스 올리기 | 거리와 관계없이 커서 아래의 건물, 주민, 사과나무, 연못, 배치한 가구, 바닥 아이템 이름을 확인한다. |

### 가판대와 작업대

둘 다 앞에서 F로 열고, F나 Esc로 닫는다. [사고파는 법과 만드는 법](Market.md)을 따로 정리했다. 카페 일은 [카페 알바](Cafe.md)에 있다.

### 사과와 물고기

1. **사과**는 열매가 달린 나무 옆에서 F로 흔든다. 세 개가 튀어 올라 바닥에 멈추면 F를 한 번씩 눌러 줍는다. 한 그루마다 플레이 시간 180초 뒤에 다시 열린다.
2. **낚시**는 I를 누르고 낚싯대를 선택해 장착한다. 이미 선택된 낚싯대를 클릭하거나 장착하기를 누르면 된다. 물가에서 F로 준비하고, 다시 F로 찌를 던진다. 약 1.65초 뒤 입질 소리와 안내가 나타나면 F로 건져 올린다. 물고기는 바로 가방에 들어간다. 한 번 더 F를 누르면 낚시를 마친다. 연못에서는 14종, 해변에서 바다로 던지면 6종이 잡힌다. 섬 둘레의 해변 어디서나 할 수 있다.
3. **가방이 가득 찼을 때** 주울 수 없는 사과는 그대로 남는다. 잡은 물고기는 물가 옆에 놓인다. 다른 물건을 내려놓은 뒤 가까이 가서 F로 주울 수 있다.

![나무에서 떨어진 사과](Gallery/Apples.png)
![찌와 입질 안내](Gallery/Fishing.png)
![해변에서 바다낚시](Gallery/SeaFishing.png)

### 가방

가방은 5열 4행의 20칸이다. 빈칸을 쓰기 전에 같은 아이템의 묶음을 채운다. **자리 옮기기**를 누르고 목적지를 클릭하면 빈칸으로 이동하고, 같은 물건끼리는 한도까지 합치고, 다른 종류끼리는 자리를 바꾼다. **정리하기**는 모든 묶음을 다시 채우고 아래 순서로 정렬한다. **한 개 내려놓기**는 선택한 칸에서 하나만 꺼낸다. 시작 도구인 낚싯대는 내려놓을 수 없다.

| 항목 | 공유 ID | 한 칸의 최대 수량 | 획득 |
| --- | --- | ---: | --- |
| 낚싯대 | `Tool.FishingRod` | 1 | 시작 시 1개 |
| 사과 | `Fruit.Apple` | 10 | 나무 흔들기와 줍기 |
| 물고기 20종 | `Fish.*` | 5 | 연못 14종, 바다 6종 ([목록](FishFossilModels.md)) |
| 화석 16종 | `Fossil.*` | 5 | 섬 잔디에서 줍기 |
| 나무 울타리 | `Furniture.Picket` | 50 | 처음 30개 |
| 꽃잎 의자 | `Furniture.Chair` | 10 | 처음 6개 |
| 마을 가로등 | `Furniture.Lamp` | 10 | 처음 6개 |
| 공원 벤치 | `Furniture.Bench` | 10 | 처음 4개 |
| 새싹 이정표 | `Furniture.Sign` | 10 | 처음 4개 |
| 꽃이불 침대 | `Furniture.Bed` | 10 | 처음 8개 |
| 편지 책상 | `Furniture.Desk` | 10 | 처음 8개 |
| 살구 소파 | `Furniture.Sofa` | 10 | 처음 8개 |

가구를 선택하고 **배치하기**를 누르면 현재 있는 집이나 섬에서 꾸미기를 시작한다. 같은 가구 칸을 한 번 더 클릭해도 된다. 가구 14종은 섬과 모든 실내에서 공통으로 사용한다. [집과 섬 꾸미기](Decoration.md)에서 가구 크기와 회전·회수 방법을 확인할 수 있다.

![가방의 묶음, 장착 상태와 아이템 상세](Gallery/Bag.png)

### 저장 범위

버전 6은 카페 재료와 알바 기록을 더했다. [카페 알바](Cafe.md)에 정리했다. 버전 5는 돈, 제작법, 가게 재고를 더했다. [가판대와 제작](Market.md)에 정리했다. 버전 4는 시간과 친밀도를 더했다. [주민의 하루](Residents.md)에 정리했다. 버전 3부터 섬과 각 실내의 가구 ID, 기준 칸, 회전 방향을 기록한다. 실내는 현관의 `Address`로 구분한다. 섬의 길 종류와 시작 가구 수령 기록도 유지한다. 버전 1과 2를 불러오면 빠진 가구만 한 번 지급한다. 가방에 빈칸이 부족하면 다음에 가방을 열 때 남은 종류를 지급한다.

이 맵은 한 명의 로컬 플레이어를 기준으로 한다. 가방 배열, 장착 여부, 바닥 아이템의 ID와 건물 주소, 공간 안의 최종 착지점, 나무별 남은 재성장 시간을 저장한다. 떨어지는 중에 저장해도 다시 열면 바닥에 놓인다. 종료한 동안 재성장 시계가 흐르지 않는다. 플레이어 위치, NPC 가방, 진행 중인 대화와 낚시는 저장하지 않는다.

변경 후 0.35초가 지나거나 월드가 닫힐 때 저장한다. 에디터 PIE는 `Orchard_Editor`, 독립 실행은 `Orchard` 슬롯을 사용한다. 각 실행 환경의 `Saved/SaveGames` 아래에 저장된다. 호환되지 않는 파일은 보존하고 그 세션에서 자동 저장을 중단한다. `-TownNoSave` 옵션과 자동화 테스트에서는 기존 저장을 읽거나 쓰지 않는다.

## 개발자용 연결 지점

- `Core/Inventory/TownItems`가 이름, 묶음 한도, 아트 키를 정의한다. 수량과 칸의 유일한 소유자는 플레이어와 NPC가 공통으로 사용하는 `UTownInventoryComponent`다. `TryAdd`는 요청 수량 전부가 들어갈 때만 반영한다.
- `UTownInteractAbility`가 F 입력을 한 번 처리하고 `UTownInteractionSubsystem`이 세션과 ASC 태그를 관리한다. 세션이 없으면 문 바로 앞의 출입, 줍기, 그 밖의 상호작용 순으로 가장 가까운 지점을 고른다. 문 앞의 물건이 가득 찬 가방 때문에 출입을 막지 않게 했다. 기본 거리는 캐릭터 중심부터 200cm다. 문은 135cm 이내에서 사용할 수 있다. 연못은 지정한 반경의 가장자리에서 거리를 잰다.
- `UTownHarvestSubsystem`이 흔들기, 월드 아이템 생성, 가방 입출고, 낚시 지급을 조율한다. `ATownFishingLine`은 찌와 물결, 회수 연출을 담당한다. 연출이 끝나기 전에 대화를 열어도 잡은 물고기가 중복 지급되지 않는다.
- 물고기가 무는 비율은 `TownItems.cpp`의 `Bites`, 바다 물고기는 `bSea`로 정한다. 같은 물에 사는 종류끼리의 비율이고 지금은 합이 각각 100이다. 바다낚시 지점은 맵에 없고 `ATownCoast`가 섬 격자의 해변 둘레에 게임 시작 때 만든다.
- `UTownOrchardSaveSubsystem`은 변경 이벤트를 모아 한 번에 저장한다. 사과나무를 추가할 때는 고유하고 바뀌지 않는 `TreeId`가 필요하다. `RegrowSeconds`는 나무의 기본값에서, `BiteDelay`는 연못의 상호작용 지점에서 바꾼다.
- 원래 테스트 맵 `/Game/SubProject/Town/Prototype/L_Town`은 상호작용 계약을 검증하기 위해 남겨 뒀다. 새 아이템 지급과 재성장은 `ATownAppleTree`, `ATownPond`, `ATownPickup`이 있는 새 맵에서 확인한다.

| 행동 | GAS 태그와 완료 시점 |
| --- | --- |
| 대화 | `State.Interaction.Talking`을 양쪽 캐릭터에 부여한다. 주민이 상대를 바라보고, 다음 F나 취소 시 원래 방향으로 돌아가며 양쪽 태그가 해제된다. |
| 집·섬 꾸미기 | `State.Island.Decorating`이 활성화되면 F를 차단한다. 꾸미기를 마치거나 플레이어가 교체되면 해제한다. |
| 나무, 줍기 | 한 번의 F로 시작과 완료를 처리한다. 성공한 줍기만 원본 액터를 제거한다. |
| 낚시 | `Equipment.Tool.FishingRod`와 실제 낚싯대가 있어야 한다. `State.Interaction.Fishing` 아래의 `Preparing`, `InProgress`, `Finished` 순서로 진행한다. 입질 후 끌어올릴 때 한 번만 지급한다. |
| 건물 출입 | F로 문 사용을 완료하고 `UTownRoomSubsystem`이 목적지 로딩, 시점 변경, 이동과 실패 복구를 맡는다. 이동 중에는 추가 입력을 받지 않는다. |
| 일반 사용 | 첫 F로 시작하며 다음 F 또는 별도 작업 매니저가 완료한다. |

## 대상 준비

- NPC는 기본으로 `TalkPoint`를 갖는다. 가구는 블루프린트에 `TownInteractionPoint`를 추가하고 손잡이처럼 실제로 사용할 위치에 배치한다.
- `Prompt`에 표시할 문구를 넣는다. `BlockedUserTags` 중 하나라도 사용자 ASC에 있으면 시작할 수 없다. `Visibility`를 막는 다른 액터가 사이에 있어도 차단된다.
- 한 지점은 한 번에 한 명이 사용한다. 의자마다 지점을 두면 각각 독립적으로 사용할 수 있다.

## 블루프린트 흐름

1. 입력 또는 AI 요청 시 월드 서브시스템의 `FindNearest`에 캐릭터를 전달한다. 반환값이 없으면 안내를 숨긴다. AI가 특정 대상을 정했다면 해당 지점으로 바로 `CheckInteraction`을 호출한다.
2. `StartInteraction(User, Point)`을 호출한다. 유효하지 않은 GUID는 요청 거절을 뜻한다.
3. 지점의 `OnStarted` 이벤트에서 전달받은 ID로 대화나 작업을 시작한다. 이벤트는 함수 반환 전에 실행될 수 있다. 작업 매니저가 이 ID를 보관한다.
4. 정상 종료 시 `CompleteInteraction`, 닫기나 능력 취소 시 `CancelInteraction`에 ID를 전달한다. 시작 이벤트 처리기가 없으면 자동 완료되지 않는다.
5. `OnEnded`에서 UI와 작업을 정리한다. 성공 처리는 `bCompleted`가 참일 때 한 번만 한다. 액터 제거로 취소될 수 있으므로 참조의 유효성을 확인한다.

거리, 시야, 활성 여부와 태그는 시작과 완료 시 검사한다. 도중에 즉시 중단하려면 해당 작업 매니저에서 취소를 호출한다. 탐색은 각 지점이 월드에 등록하고 해제하는 목록에 한정한다.

## 검증

Unreal Editor의 Session Frontend에서 `SubProject.`를 검색한다. `GAS.Characters`와 `Interaction.PIE`가 공통 능력과 취소를, `Inventory.Storage`가 묶음과 용량을, `Inventory.OrchardPIE`가 새 맵의 수확과 낚시, 복원을 검증한다. `Decoration.IslandPIE`는 실외 가구와 길 편집을, `Housing.IslandGrid`는 좌표와 면적을, `Housing.DoorsPIE`는 모든 현관 왕복과 주소별 저장을, `Housing.Preview` 세 가지는 각 실내 레벨의 단독 실행을 검사한다. `Market`은 거래와 제작을, `Cafe`는 주문과 정산을 검사한다. [모델과 효과음 제작 문서](OrchardArt.md)에 블렌더 파일과 재현 절차를 정리했다.

## Windows 개발 빌드

준비된 로컬 빌드는 [SubProject.exe](../Builds/Orchard/Windows/SubProject.exe)로 실행한다. 같은 폴더의 `Engine`과 `SubProject`를 함께 둔다. 기본 창 크기는 1440×810이며 프레임 제한은 60fps다. 게임 창을 닫거나 Alt+F4를 누르면 종료된다. 빌드를 교체하려면 먼저 `SubProject/Saved/SaveGames`의 기존 저장 파일을 보관한다.

빌드에 사용한 UE 버전은 5.7.4다. 이 PC에서는 전역으로 설정된 MSVC 14.38로 게임을 링크할 때 표준 라이브러리 심볼을 찾지 못했다. 아래 예시는 전역 설정을 변경하지 않고 설치된 14.44를 해당 명령에만 지정한다. 프로젝트 루트에서 실행하면 `Saved/StagedBuilds/Windows`가 다시 생성된다. 게임을 직접 플레이할 때는 별도로 복사한 배포용 폴더를 사용한다.

```powershell
$batch = 'D:\EpicGames\UE_5.7\Engine\Build\BatchFiles'
$project = "$PWD\SubProject.uproject"
& "$batch\Build.bat" SubProjectEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE
if ($LASTEXITCODE -ne 0) { throw 'Editor build failed' }
& "$batch\RunUAT.bat" "-ScriptsForProject=$project" BuildCookRun "-project=$project" -noP4 -unattended -utf8output -platform=Win64 -clientconfig=Development -build -cook -stage '-map=/Game/SubProject/Town/Orchard/L_Orchard+/Game/SubProject/Object/Building/Interiors/L_Home+/Game/SubProject/Object/Building/Interiors/L_Resident+/Game/SubProject/Object/Building/Interiors/L_Hall' -pak -iostore -compressed -nodebuginfo -nocompileeditor -skipbuildeditor '-ubtargs=-CompilerVersion=14.44.35207'
```

개발 빌드에 `-TownNoSave -ExecCmds=Town.Gallery`를 붙이면 실제 가방 버튼과 슬롯을 화면 좌표로 누르며 수확과 낚시, 해안과 방 세 종류의 출입을 재현한다. 추가로 `-RoomsOnly`를 주면 해변부터 확인한다. 테스트가 끝나면 자동 종료하고 그 게임의 `Saved/TownGallery`에 캡처를 남긴다. 이 검사는 일반 플레이 시작 시에는 작동하지 않는다.
