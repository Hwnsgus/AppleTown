# 사과마을 협업 안내

2027-01-02 · Unreal Engine 5.7 · 모듈 `SubProject` · 저장 버전 **13**

새 작업을 시작할 때 [AGENTS.md](AGENTS.md)의 컴포넌트와 GAS 규칙, [전체 인수인계](Docs/Handover.md)의 설계 결정, 수정할 경로의 하위 지침을 먼저 읽는다. 이 파일과 프로젝트 안의 문서로 Claude Code와 Codex가 작업 상태를 공유한다.

## 최신 작업

- [옷가게와 옷장](Docs/Boutique.md): 보글에게서 날마다 바뀌는 옷과 모자를 사고 반값에 되판다. 산 것은 폰의 옷장에서 갈아입는다. 물건 하나는 모양과 색까지 정해진 `FTownCloth`이고, 진열은 섬과 날짜에서 뽑아 저장하지 않는다. 가진 옷은 개인 기록의 `Clothes`에 있고 지금 입은 것은 언제나 가진 것으로 본다. 가졌는지는 `UTownWardrobeSubsystem`에 묻는다. 모델을 옆에 세우는 화면은 `UTownFittingDesk`를 이어받고, 열려 있는지는 `ATownController::Fitting()`으로 본다. 새 옷은 목록에 `StyleCloth` 한 줄만 더한다. 친구도 방장의 가게에서 산다. 대사만 넣을 때는 `Tools/NPC/import_dialogue.py`를 쓴다(맵을 다시 저장하지 않는다).

- [플레이어 꾸미기](Docs/Customization.md)는 정식 부품 87개와 모양·색 101줄이 있다. 새 섬에서는 이름을 정한 뒤 [내 모습](Docs/Customization.md#내-모습-화면)이 한 번 열린다. 하던 섬에서는 폰으로 연다. 화면은 목록만 보고 그리므로 줄을 더해도 고치지 않는다. 고르는 중에는 `ATownStyleStage`의 인형만 입고, 저장해야 플레이어와 친구에게 간다. 고른 모습은 개인 기록의 `Style`에 ID로 저장하고, 고를 수 있는 것은 `Player/Customization/TownStyleCatalog.cpp`에 한 줄씩 더한다. 아무것도 고르지 않은 플레이어는 종류마다 첫 줄을 입고, 부품 파일이 빠지면 기존 핍으로 보인다. **모자와 옷은 화면에 탭이 없다.** [새 섬에서 한 번 무작위로](Docs/Customization.md#새-섬의-첫-옷) 받고 그 뒤에는 [옷가게](Docs/Boutique.md)에서 산다. 눈을 감을 때는 `Lids`로 [바꿔 보인다](Docs/Customization.md#감은-눈). ID와 칸 이름은 바꾸지 않는다. 모습을 바꿀 때는 `UTownStyleSubsystem::Choose`, 가졌는지는 `MayWear`만 쓴다. 정식 부품은 [내보낸 뒤](Docs/Customization.md#부품을-넣는-순서) `import_orchard.py -ArtGroup=PlayerParts -PlayerPartsFinal`로 가져온다. 전체 가져오기는 이 부품을 건너뛴다. `TalkVersion`은 5다.

- [다섯 주민의 집](Docs/Residents.md#다섯-집의-가구)에 집주인 가구를 놓았다. 저장 버전은 13이고 `FTownRoomLayout.bUseResidentFurniture`는 기본값이 false다. 저장 목록은 플레이어 가구만 담는다. 실제 배치는 `UTownDecorationSubsystem::Pieces(주소)`로 읽는다.

- [장미 세 단계](Docs/FieldTools.md#장미-세-단계)는 기존 Sprouts 원본에서 `SM_Rose0`~`SM_Rose2`만 임포트했다. `Town.RoseGallery`로 섬에 심은 모습과 위에서 본 꽃잎을 확인할 수 있다.

- [멀티플레이](Docs/Multiplayer.md) 1~5단계를 마쳤다. 저장 파일 하나에 섬 기록(`Island`)과 개인 기록(`Personal`)이 따로 있다. 방장의 섬에 4명까지 들어와 같은 마을을 보고, 손님도 줍고 잡고 낚시하고 대화하고 집에 드나들고, 가판대·카페·방장의 가게에서 산다. 손님이 값을 내는 일은 `Core/Trade/TownDealSubsystem`만 거친다. 누가 어느 집에 있는지는 `UTownRoomSubsystem::AddressOf(User)`로 묻고, 가구는 `Pieces(집 주소)`로 읽는다. 섬에 있는 모두가 누워야 아침이 되고, 넘겨도 되는지는 `UTownRestSubsystem::MaySkipTime`만 정한다. 사람의 이름은 `UTownNameSubsystem::NameOf(User)`로 읽는다. 다른 사람에게 보일 내 정보(이름과 모습)는 `FTownCard`에 싣는다. 접속은 `Town/Session/TownSessionSubsystem`에서만 다룬다. 폰의 친구 초대는 [스팀](Docs/Multiplayer.md#스팀으로-친구-초대)을 쓰고(시험용 번호 480. 등록하면 [할 일](Docs/Multiplayer.md#번호를-받은-뒤)을 따른다. 배포용 빌드는 `SteamDevAppId`를 읽지 않는다), 스팀 이름과 번호는 저장과 로그에 남기지 않는다. 게임을 여는 시험에는 `-nosteam`을 붙인다. 방장은 폰의 놀러 온 친구 앱에서 편집 권한을 주거나 돌려보낸다. 섬을 바꿔도 되는지는 `UTownEditPassComponent::Allows(User)`로 묻는다. 손님에게 F 대상을 열 때는 `UTownInteractionPoint::IsShared`에 더하고, 나누기 전에는 `ATownCharacterBase::IsVisitor()`로 막는다. 한 사람에게 보일 글과 소리는 `User->Tell`, `Hear`로 보낸다.
- 주민 한 명이 12~24시에 [몽글 카페](Docs/Cafe.md)에서 일하고, 집에 깨어 있는 주민은 [초대 없이 만난다](Docs/Residents.md). 마을 공통의 무작위는 `UTownIslandSubsystem::Stream(목적, 날짜)`로 뽑는다.
- 새 섬은 [시드마다 강, 집, 시설의 자리가 다르다](Docs/Island.md#시드로-만드는-새-섬). 시드가 0인 기존 저장은 레벨 배치 그대로 연다. 배치 규칙을 바꾸면 이미 만든 섬이 움직이므로 `SubProject.Island.Plan`의 고정값을 고치지 않는다. 좌표를 고정해 쓰는 시험은 `-IslandSeed=0`으로 연다.
- [현관문](Docs/Island.md#출입과-실내)은 드나드는 동안 `ATownDoorLeaf`가 대신 선다. 건물 모델을 고치면 `build_doors.py`도 다시 돌린다. [전시관](Docs/MuseumModels.md#방-구성)의 높은 벽과 시점은 `UTownGallerySubsystem`이 입장할 때 덧씌운다. 손님이 있는 집의 주민은 [집 안을 돌아다닌다](Docs/Residents.md).
- [SUBPJ 공동 작업표](Docs/SubPJ.md)에 Claude 프로젝트 5개 스레드의 결론, 적용된 작업과 미구현 요구를 구분했다. Claude는 주민의 실내 생활과 대화 합류, 새 섬·초기 직원, 문과 전시관을 맡는다. 공용 파일은 수정 직전에 다시 읽는다.
- Codex 쪽은 [Pip의 관절과 달리기](Docs/OrchardArt.md#플레이어-관절과-손도구), [야외 우클릭 드래그](Docs/Interaction.md), [폰과 손도구](Docs/Phone.md), [게임 달력](Docs/Residents.md)을 적용했다. [삽·돋보기·잠자리채](Docs/FieldTools.md)는 야외에서 E로 쓴다. R로 심을 식물과 뽑기를 바꾼다. v12에서 기준일, 마지막 저장 UTC, 식물과 당일 발굴·채집 기록을 더했다. 새 섬은 윈도우 날짜와 시각으로 시작하고, 종료 중에는 실제 하루가 게임 하루다.

- 기존 주민 9명은 블렌더와 언리얼에 [SD 얼굴](Docs/OrchardArt.md#주민-얼굴)을 반영했다. [곤충 주민 40명](ArtSource/InsectResidents.blend)은 블렌더와 [외형 도감](Docs/InsectResidents.html)에서 확인한다. 눈은 깜빡임용 `Eyes` 부품을 유지한다. 기본 외형에서 모자와 목도리만 뺐다.
- `Docs/`와 `Tools/`는 현재 Git에서 제외된다. 다른 PC에서 모델을 다시 생성하려면 로컬 `Tools/Art/`도 필요하다.
- [스마트폰, 도감, 창고](Docs/Phone.md): **P**로 모든 편의 기능을 연다. 화면에 늘 떠 있는 버튼을 새로 만들지 말고 앱으로 넣는다.
- [가구 도감 인수인계](Docs/FurnitureCatalog.md)에 **G** 조작, 획득 판정, 저장 호환, 에셋 경로, 재현 명령과 확인 결과가 있다. [가구 57종 명세](Docs/FurnitureList.md)는 아이콘, ID, 크기, 가격과 제작법을 담는다.
- 새 섬은 **0/57**로 시작한다. 선물 9종은 **이사 선물 받기**로 지급한다. 자동 검사에서 준비물이 필요하면 `UTownOrchardSaveSubsystem::OfferFurniture(Player)`를 한 번 호출한다. 게임 시작 시 일괄 지급하면 처음부터 물음표가 사라진다.
- 도감은 `Player/Catalog`와 `Player/UI/TownCatalogHUD`가 맡는다. 배치 규칙은 [꾸미기](Docs/Decoration.md), 재료와 가격은 [상점과 제작](Docs/Market.md), 점장·대출·박물관은 [시설](Docs/Services.md)에서 계속 관리한다.
- [통합 Blender 파일](ArtSource/Library/OrchardFurniture.blend)과 [가구표 한 장](Docs/Gallery/FurnitureIndex.png)에서 기존 48종을 분류별로 확인할 수 있다. 통합 파일은 참조용이며 실제 원본은 오브젝트의 `SourceFile`에 적혀 있다.
- [도감용 Blender 원본](ArtSource/Catalog.blend)에 신규 34종이 있다. 상점·주민·건물과 레벨을 다시 만들 필요가 없다. 가구 ID와 `TownItems::Catalog()`에서 가구끼리의 순서를 유지한다. 새 항목은 기존 가구 뒤에 추가한다.

- 박물관은 중앙 방에서 과일관, 물고기관, 화석관(각 24×24)으로 이어진다. 구조와 고치는 법은 [시설](Docs/Services.md), 모델은 [전시방 모델](Docs/MuseumModels.md)에 있다.
- 작업 폴더는 git 저장소인 `D:\git\AppleTown`이다. 이전의 `D:\Unreal Project\SubProject`는 원본으로 보관하고 고치지 않는다.

## 이어서 작업할 때

1. 이 프로젝트의 파일을 여러 편집기가 같이 쓸 수 있다. 저장, 아이템, 입력, HUD, 테스트, 임포트 스크립트는 수정 직전에 최신 내용을 다시 읽고 변경한 부분만 합친다. 같은 타깃의 빌드와 패키징을 겹쳐 실행하지 않는다.
2. `TownOrchardSave`의 v8 대출·박물관과 v9 도감·당일 진열, v10 창고·수집품 기록, v11 카페 직원·금고·섬 시드와 v12 시계·식물·당일 기록, v13 섬·개인 기록 분리를 모두 보존한다. 새 필드는 둘 중 한쪽에만 둔다. v12까지의 `_DEPRECATED` 필드는 옛 저장을 읽는 데 쓰므로 지우지 않는다. 필드를 바꾸면 이전 버전 처리도 확인한다. 도감 발견 기록을 현재 보유 수량만으로 다시 만들면 판매한 물건의 기록을 잃는다.
3. 사용자 원본 `Saved/SaveGames`를 테스트에 직접 사용하지 않는다. [검증 스크립트](Tools/Dev/check_catalog.ps1)는 `Saved/DecorQA` 아래에 새 시험 폴더를 만들고 이전 저장은 복사해서 연다. 주민 모델과 수동으로 수정한 맵은 보존한다.
4. 마무리할 때 해당 기능 문서와 [전체 인수인계](Docs/Handover.md)에 변경 파일, 저장 버전, 실제 검증 결과, 확인하지 못한 항목을 기록한다. 다른 작업자의 미완료 사항은 남겨 둔다.
