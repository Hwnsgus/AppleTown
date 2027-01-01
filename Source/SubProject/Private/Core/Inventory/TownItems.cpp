#include "Core/Inventory/TownItems.h"

using EGroup = ETownFurnitureGroup;

#define LOCTEXT_NAMESPACE "TownItems"
TConstArrayView<FTownItemSpec> TownItems::Catalog()
{
    static const FTownItemSpec Items[] = {
        {Rod, 1, LOCTEXT("Rod", "낚싯대"), LOCTEXT("RodHint", "장착하고 물가에서 F를 눌러 보세요."), TEXT("Rod")},
        {Apple, 10, LOCTEXT("Apple", "사과"), LOCTEXT("AppleHint", "햇볕이 닿은 쪽부터 발그레 익었어요."), TEXT("Apple"), {0,0}, 20, true},
        {Pear, 10, LOCTEXT("Pear", "배"), LOCTEXT("PearHint", "한 입 베어 물면 시원한 물소리가 나요."), TEXT("Pear"), {0,0}, 30, true},
        {Peach, 10, LOCTEXT("Peach", "복숭아"), LOCTEXT("PeachHint", "보송보송해서 자꾸만 쓰다듬게 돼요."), TEXT("Peach"), {0,0}, 40, true},
        {Orange, 10, LOCTEXT("Orange", "오렌지"), LOCTEXT("OrangeHint", "껍질을 까기도 전에 향기가 먼저 인사해요."), TEXT("Orange"), {0,0}, 35, true},
        {Cherry, 10, LOCTEXT("Cherry", "체리"), LOCTEXT("CherryHint", "꼭지 하나에 둘이서 사이좋게 달렸어요."), TEXT("Cherry"), {0,0}, 45, true},
        {Persimmon, 10, LOCTEXT("Persimmon", "감"), LOCTEXT("PersimmonHint", "가을 햇살을 가득 담아 말랑해졌어요."), TEXT("Persimmon"), {0,0}, 35, true},
        {Minnow, 5, LOCTEXT("Minnow", "피라미"), LOCTEXT("MinnowHint", "은빛 비늘이 물결처럼 반짝여요."), TEXT("Minnow"), {0,0}, 60, true, EGroup::All, 17},
        {Carp, 5, LOCTEXT("Carp", "붕어"), LOCTEXT("CarpHint", "수련 잎 그늘을 좋아하는 물고기예요."), TEXT("Carp"), {0,0}, 120, true, EGroup::All, 14},
        {Koi, 5, LOCTEXT("Koi", "비단잉어"), LOCTEXT("KoiHint", "하얀 몸에 붉은 무늬가 한 마리마다 달라요."), TEXT("Koi"), {0,0}, 400, true, EGroup::All, 4},
        {Trout, 5, LOCTEXT("Trout","무지개송어"), LOCTEXT("TroutHint","옆구리를 따라 분홍빛 띠가 흘러요."), TEXT("Trout"), {0,0}, 180, true, EGroup::All, 6},
        {Salmon, 5, LOCTEXT("Salmon","연어"), LOCTEXT("SalmonHint","바다에서 자라 태어난 강으로 돌아와요."), TEXT("Salmon"), {0,0}, 480, true, EGroup::All, 3},
        {Bass, 5, LOCTEXT("Bass","배스"), LOCTEXT("BassHint","옆줄을 따라 짙은 띠가 이어져요."), TEXT("Bass"), {0,0}, 200, true, EGroup::All, 7},
        {Mandarin, 5, LOCTEXT("Mandarin","쏘가리"), LOCTEXT("MandarinHint","표범 같은 무늬로 바위틈에 숨어요."), TEXT("Mandarin"), {0,0}, 450, true, EGroup::All, 4},
        {Pike, 5, LOCTEXT("Pike","강꼬치고기"), LOCTEXT("PikeHint","납작한 주둥이로 순식간에 물어요."), TEXT("Pike"), {0,0}, 500, true, EGroup::All, 3},
        {Bluegill, 5, LOCTEXT("Bluegill","블루길"), LOCTEXT("BluegillHint","아가미 뒤에 짙은 점이 하나 있어요."), TEXT("Bluegill"), {0,0}, 130, true, EGroup::All, 8},
        {Goldfish, 5, LOCTEXT("Goldfish","금붕어"), LOCTEXT("GoldfishHint","살랑거리는 꼬리가 꽃잎 같아요."), TEXT("Goldfish"), {0,0}, 150, true, EGroup::All, 9},
        {Guppy, 5, LOCTEXT("Guppy","구피"), LOCTEXT("GuppyHint","몸보다 화려한 꼬리를 펼쳐요."), TEXT("Guppy"), {0,0}, 160, true, EGroup::All, 7},
        {Loach, 5, LOCTEXT("Loach","미꾸라지"), LOCTEXT("LoachHint","미끌미끌, 진흙 속이 제일 편해요."), TEXT("Loach"), {0,0}, 90, true, EGroup::All, 10},
        {Catfish, 5, LOCTEXT("Catfish","메기"), LOCTEXT("CatfishHint","긴 수염으로 어두운 강바닥을 더듬어요."), TEXT("Catfish"), {0,0}, 240, true, EGroup::All, 5},
        {Eel, 5, LOCTEXT("Eel","뱀장어"), LOCTEXT("EelHint","강에서 살다가 먼바다로 떠나요."), TEXT("Eel"), {0,0}, 460, true, EGroup::All, 3},
        {Clown, 5, LOCTEXT("Clown","흰동가리"), LOCTEXT("ClownHint","말미잘 사이를 집처럼 드나들어요."), TEXT("Clown"), {0,0}, 160, true, EGroup::All, 20, true},
        {Angel, 5, LOCTEXT("Angel","제왕엔젤피시"), LOCTEXT("AngelHint","노란 몸에 푸른 줄무늬가 또렷해요."), TEXT("Angel"), {0,0}, 420, true, EGroup::All, 10, true},
        {Tang, 5, LOCTEXT("Tang","블루탱"), LOCTEXT("TangHint","새파란 몸에 노란 꼬리가 반짝여요."), TEXT("Tang"), {0,0}, 240, true, EGroup::All, 15, true},
        {Puffer, 5, LOCTEXT("Puffer","복어"), LOCTEXT("PufferHint","놀라면 몸을 둥글게 부풀려요."), TEXT("Puffer"), {0,0}, 260, true, EGroup::All, 13, true},
        {Bream, 5, LOCTEXT("Bream","참돔"), LOCTEXT("BreamHint","분홍 비늘에 푸른 점이 별처럼 박혔어요."), TEXT("Bream"), {0,0}, 180, true, EGroup::All, 22, true},
        {Flounder, 5, LOCTEXT("Flounder","넙치"), LOCTEXT("FlounderHint","두 눈이 모두 왼쪽에 모여 있어요."), TEXT("Flounder"), {0,0}, 200, true, EGroup::All, 20, true},
        {Fence, 50, LOCTEXT("Fence","나무 울타리"), LOCTEXT("FenceHint","한 칸씩 이어 작은 정원을 만들어요."), TEXT("Picket"), {1,1}, 30, false, EGroup::Garden},
        {Chair, 10, LOCTEXT("Chair","꽃잎 의자"), LOCTEXT("ChairHint","꽃 한 송이와 포근한 노란 방석."), TEXT("Chair"), {1,1}, 240, false, EGroup::Seat},
        {Lamp, 10, LOCTEXT("Lamp","마을 가로등"), LOCTEXT("LampHint","산책길을 따라 세워 보세요."), TEXT("Lamp"), {1,1}, 140, false, EGroup::Lighting},
        {Bench, 10, LOCTEXT("Bench","공원 벤치"), LOCTEXT("BenchHint","옆자리에 친구를 위한 여유가 있어요."), TEXT("Bench"), {2,1}, 180, false, EGroup::Seat},
        {Sign, 10, LOCTEXT("Sign","새싹 이정표"), LOCTEXT("SignHint","화살표를 돌려 길을 알려 주세요."), TEXT("Sign"), {1,1}, 100, false, EGroup::Garden},
        {Bed, 10, LOCTEXT("Bed","꽃이불 침대"), LOCTEXT("BedHint","민트빛 조각 이불에 꽃이 피었어요."), TEXT("Bed"), {1,2}, 460, false, EGroup::Table},
        {Desk, 10, LOCTEXT("Desk","편지 책상"), LOCTEXT("DeskHint","초록 갓 아래 편지지를 펼쳐 뒀어요."), TEXT("Desk"), {2,1}, 160, false, EGroup::Table},
        {Sofa, 10, LOCTEXT("Sofa","살구 소파"), LOCTEXT("SofaHint","폭신한 쿠션 두 개가 나란히 기대 있어요."), TEXT("Sofa"), {2,1}, 640, false, EGroup::Seat},
        {Workbench, 10, LOCTEXT("Workbench","튼튼 작업대"), LOCTEXT("WorkbenchHint","놓아두고 F를 누르면 무엇이든 만들 수 있어요."), TEXT("Workbench"), {2,1}, 90, false, EGroup::Storage},
        {Table, 10, LOCTEXT("Table","찻잔 탁자"), LOCTEXT("TableHint","찻잔이 두 개예요. 누구를 부를까요?"), TEXT("Table"), {1,1}, 110, false, EGroup::Table},
        {Planter, 10, LOCTEXT("Planter","들꽃 화단"), LOCTEXT("PlanterHint","돌 틈에서도 꽃은 색색으로 피어요."), TEXT("Planter"), {1,1}, 200, false, EGroup::Garden},
        {Shelf, 10, LOCTEXT("Shelf","이야기 책장"), LOCTEXT("ShelfHint","마을 이야기가 칸칸이 꽂혀 있어요."), TEXT("Shelf"), {2,1}, 480, false, EGroup::Storage},
        {Campfire, 10, LOCTEXT("Campfire","모닥불"), LOCTEXT("CampfireHint","저녁이 되면 주변을 따뜻하게 밝혀요."), TEXT("Campfire"), {1,1}, 150, false, EGroup::Lighting},
        {Stool, 10, LOCTEXT("Stool","그루터기 의자"), LOCTEXT("StoolHint","나이테 위에 폭신한 방석을 올렸어요."), TEXT("Stool"), {1,1}, 100, false, EGroup::Seat},
        {Deckchair, 10, LOCTEXT("Deckchair","파도 긴의자"), LOCTEXT("DeckchairHint","줄무늬 천에 누우면 바다가 생각나요."), TEXT("Deckchair"), {1,2}, 200, false, EGroup::Seat},
        {ShellSeat, 10, LOCTEXT("ShellSeat","진주 조개 의자"), LOCTEXT("ShellSeatHint","조개껍데기에 진주 쿠션을 쏙."), TEXT("ShellSeat"), {1,1}, 320, false, EGroup::Seat},
        {MoonBed, 10, LOCTEXT("MoonBed","초승달 침대"), LOCTEXT("MoonBedHint","두 사람이 덮어도 넉넉한 밤하늘 이불."), TEXT("MoonBed"), {2,2}, 740, false, EGroup::Table},
        {Picnic, 10, LOCTEXT("Picnic","소풍 식탁"), LOCTEXT("PicnicHint","체크무늬 보 위에 사과를 나눠 뒀어요."), TEXT("Picnic"), {2,1}, 280, false, EGroup::Table},
        {Nightstand, 10, LOCTEXT("Nightstand","잠자리 협탁"), LOCTEXT("NightstandHint","책갈피를 꽂아 두면 내일도 이어 읽어요."), TEXT("Nightstand"), {1,1}, 120, false, EGroup::Table},
        {Dresser, 10, LOCTEXT("Dresser","무지개 서랍장"), LOCTEXT("DresserHint","양말 한 짝은 분명 이 안에 있어요."), TEXT("Dresser"), {1,1}, 240, false, EGroup::Storage},
        {Wardrobe, 10, LOCTEXT("Wardrobe","도토리 옷장"), LOCTEXT("WardrobeHint","가을 외투에선 아직 숲 냄새가 나요."), TEXT("Wardrobe"), {2,1}, 430, false, EGroup::Storage},
        {Cubby, 10, LOCTEXT("Cubby","우편 정리장"), LOCTEXT("CubbyHint","색깔별로 편지와 소포를 나눠 둬요."), TEXT("Cubby"), {2,1}, 260, false, EGroup::Storage},
        {Sewing, 10, LOCTEXT("Sewing","재봉 작업대"), LOCTEXT("SewingHint","실패를 돌리면 꽃무늬 천이 조금씩 나와요."), TEXT("Sewing"), {2,1}, 350, false, EGroup::Storage},
        {TulipLight, 10, LOCTEXT("TulipLight","튤립 스탠드"), LOCTEXT("TulipLightHint","꽃봉오리 셋이 저녁이면 환해져요."), TEXT("TulipLight"), {1,1}, 180, false, EGroup::Lighting},
        {FloorLight, 10, LOCTEXT("FloorLight","반딧불 바닥등"), LOCTEXT("FloorLightHint","밤길을 따라 작은 빛을 이어 보세요."), TEXT("FloorLight"), {1,1}, 90, false, EGroup::Lighting},
        {StarLantern, 10, LOCTEXT("StarLantern","별빛 랜턴"), LOCTEXT("StarLanternHint","밤하늘에서 별 하나를 빌려 왔어요."), TEXT("StarLantern"), {1,1}, 210, false, EGroup::Lighting},
        {Rocket, 10, LOCTEXT("Rocket","혜성 모형 로켓"), LOCTEXT("RocketHint","동그란 창 너머로 은하수가 보여요."), TEXT("Rocket"), {1,1}, 330, false, EGroup::Lighting},
        {Oven, 10, LOCTEXT("Oven","체리 오븐"), LOCTEXT("OvenHint","노릇노릇 구워지는 빵을 구경해요."), TEXT("Oven"), {1,1}, 310, false, EGroup::Kitchen},
        {Fridge, 10, LOCTEXT("Fridge","민트 냉장고"), LOCTEXT("FridgeHint","여행지에서 모은 자석을 붙여 뒀어요."), TEXT("Fridge"), {1,1}, 380, false, EGroup::Kitchen},
        {CoffeeCart, 10, LOCTEXT("CoffeeCart","모닝 커피차"), LOCTEXT("CoffeeCartHint","동네 한 바퀴에 커피 향이 따라와요."), TEXT("CoffeeCart"), {2,1}, 400, false, EGroup::Kitchen},
        {BakeryCase, 10, LOCTEXT("BakeryCase","빵집 진열대"), LOCTEXT("BakeryCaseHint","오늘의 첫 빵은 동글동글한 단팥빵."), TEXT("BakeryCase"), {2,1}, 420, false, EGroup::Kitchen},
        {TeaShelf, 10, LOCTEXT("TeaShelf","꽃차 찻장"), LOCTEXT("TeaShelfHint","어느 찻잔으로 마실지 골라 보세요."), TEXT("TeaShelf"), {1,1}, 200, false, EGroup::Kitchen},
        {Gelato, 10, LOCTEXT("Gelato","젤라토 수레"), LOCTEXT("GelatoHint","딸기와 레몬을 한 스푼씩 담았어요."), TEXT("Gelato"), {2,1}, 360, false, EGroup::Kitchen},
        {Washstand, 10, LOCTEXT("Washstand","물방울 세면대"), LOCTEXT("WashstandHint","거울 앞에 칫솔 두 개가 나란히 서요."), TEXT("Washstand"), {1,1}, 190, false, EGroup::Bath},
        {Bathtub, 10, LOCTEXT("Bathtub","구름 거품 욕조"), LOCTEXT("BathtubHint","작은 오리가 거품 사이를 헤엄쳐요."), TEXT("Bathtub"), {2,1}, 370, false, EGroup::Bath},
        {Washer, 10, LOCTEXT("Washer","소다 세탁기"), LOCTEXT("WasherHint","둥근 창에 비눗방울이 맺혀 있어요."), TEXT("Washer"), {1,1}, 320, false, EGroup::Bath},
        {Laundry, 10, LOCTEXT("Laundry","산들 빨랫대"), LOCTEXT("LaundryHint","햇살이 수건과 양말 사이에 걸렸어요."), TEXT("Laundry"), {2,1}, 150, false, EGroup::Bath},
        {Mirror, 10, LOCTEXT("Mirror","호수 전신거울"), LOCTEXT("MirrorHint","잔잔한 물빛이 도는 타원 거울이에요."), TEXT("Mirror"), {1,1}, 210, false, EGroup::Bath},
        {Hamper, 10, LOCTEXT("Hamper","버들 빨래통"), LOCTEXT("HamperHint","갓 갠 수건을 포개 담았어요."), TEXT("Hamper"), {1,1}, 100, false, EGroup::Bath},
        {Keyboard, 10, LOCTEXT("Keyboard","노을 전자건반"), LOCTEXT("KeyboardHint","하얀 건반 위에 노을이 내려앉았어요."), TEXT("Keyboard"), {2,1}, 390, false, EGroup::Hobby},
        {Gramophone, 10, LOCTEXT("Gramophone","나팔꽃 축음기"), LOCTEXT("GramophoneHint","황금 나팔 안에 꽃술이 숨어 있어요."), TEXT("Gramophone"), {1,1}, 290, false, EGroup::Hobby},
        {Telescope, 10, LOCTEXT("Telescope","별자리 망원경"), LOCTEXT("TelescopeHint","가장 밝은 별에 이름을 지어 주세요."), TEXT("Telescope"), {1,1}, 280, false, EGroup::Hobby},
        {Easel, 10, LOCTEXT("Easel","들녘 이젤"), LOCTEXT("EaselHint","한 뼘짜리 캔버스에 담은 마을 풍경."), TEXT("Easel"), {1,1}, 160, false, EGroup::Hobby},
        {Surfboard, 10, LOCTEXT("Surfboard","물결 서핑보드"), LOCTEXT("SurfboardHint","바닷바람을 기다리는 파도 무늬 보드."), TEXT("Surfboard"), {1,1}, 220, false, EGroup::Hobby},
        {Barbell, 10, LOCTEXT("Barbell","새벽 운동대"), LOCTEXT("BarbellHint","조금씩 무게를 늘려 가는 재미가 있죠."), TEXT("Barbell"), {2,1}, 300, false, EGroup::Hobby},
        {Fountain, 10, LOCTEXT("Fountain","연꽃 분수"), LOCTEXT("FountainHint","연잎을 타고 물방울이 톡톡 떨어져요."), TEXT("Fountain"), {2,2}, 500, false, EGroup::Garden},
        {Birdhouse, 10, LOCTEXT("Birdhouse","지붕 새집"), LOCTEXT("BirdhouseHint","현관에 작은 횃대를 달아 뒀어요."), TEXT("Birdhouse"), {1,1}, 140, false, EGroup::Garden},
        {Citrus, 10, LOCTEXT("Citrus","금귤 화분"), LOCTEXT("CitrusHint","작은 해가 가지마다 열렸어요."), TEXT("Citrus"), {1,1}, 170, false, EGroup::Garden},
        {Branch, 30, LOCTEXT("Branch","나뭇가지"), LOCTEXT("BranchHint","나무 아래에 떨어져 있어요. 판자의 재료예요."), TEXT("Branch"), {0,0}, 10, true},
        {Stone, 30, LOCTEXT("Stone","돌멩이"), LOCTEXT("StoneHint","풀밭 여기저기에 있어요. 묵직하고 단단해요."), TEXT("Stone"), {0,0}, 12, true},
        {Flower, 30, LOCTEXT("Flower","들꽃"), LOCTEXT("FlowerHint","날마다 다른 자리에 피어나요."), TEXT("Flower"), {0,0}, 16, true},
        {Shell, 30, LOCTEXT("Shell","조가비"), LOCTEXT("ShellHint","모래사장에서 주워요. 빛을 은은하게 비춰요."), TEXT("Shell"), {0,0}, 24, true},
        {Plank, 30, LOCTEXT("Plank","판자"), LOCTEXT("PlankHint","작업대에서 나뭇가지를 다듬어 만들어요."), TEXT("Plank"), {0,0}, 12},
        {Cloth, 30, LOCTEXT("Cloth","포근한 천"), LOCTEXT("ClothHint","가판대에서 늘 살 수 있어요."), TEXT("Cloth"), {0,0}, 60},
        {FossilAmmonite, 5, LOCTEXT("FossilAmmonite","암모나이트"), LOCTEXT("FossilAmmoniteHint","소라처럼 돌돌 말린 아주 오래된 바다 친구."), TEXT("FossilAmmonite"), {0,0}, 180, true},
        {FossilTrilobite, 5, LOCTEXT("FossilTrilobite","삼엽충"), LOCTEXT("FossilTrilobiteHint","등껍질의 줄무늬가 세 갈래로 나뉘어 있어요."), TEXT("FossilTrilobite"), {0,0}, 160, true},
        {FossilFish, 5, LOCTEXT("FossilFish","물고기 화석"), LOCTEXT("FossilFishHint","가시 하나하나가 돌 속에 고스란히 남았어요."), TEXT("FossilFish"), {0,0}, 220, true},
        {FossilLeaf, 5, LOCTEXT("FossilLeaf","나뭇잎 화석"), LOCTEXT("FossilLeafHint","먼 옛날의 숲이 돌 위에 찍혀 있어요."), TEXT("FossilLeaf"), {0,0}, 120, true},
        {FossilTooth, 5, LOCTEXT("FossilTooth","공룡 이빨"), LOCTEXT("FossilToothHint","뾰족하지만 이제는 아무도 물지 않아요."), TEXT("FossilTooth"), {0,0}, 260, true},
        {FossilFootprint, 5, LOCTEXT("FossilFootprint","공룡 발자국"), LOCTEXT("FossilFootprintHint","누군가 이 길을 먼저 걸어갔어요."), TEXT("FossilFootprint"), {0,0}, 240, true},
        {FossilEgg, 5, LOCTEXT("FossilEgg","공룡 알"), LOCTEXT("FossilEggHint","귀를 대 보면 두근거리는 기분이 들어요."), TEXT("FossilEgg"), {0,0}, 300, true},
        {FossilAmber, 5, LOCTEXT("FossilAmber","호박"), LOCTEXT("FossilAmberHint","꿀빛 보석 안에 작은 시간이 멈춰 있어요."), TEXT("FossilAmber"), {0,0}, 280, true},
        {FossilSkullRex, 5, LOCTEXT("FossilSkullRex","티라노사우루스 머리뼈"), LOCTEXT("FossilSkullRexHint","바나나만 한 이빨이 줄지어 있어요."), TEXT("FossilSkullRex"), {0,0}, 420, true},
        {FossilSkullBaryonyx, 5, LOCTEXT("FossilSkullBaryonyx","바리오닉스 머리뼈"), LOCTEXT("FossilSkullBaryonyxHint","악어처럼 긴 주둥이로 물고기를 잡았어요."), TEXT("FossilSkullBaryonyx"), {0,0}, 360, true},
        {FossilSkullRaptor, 5, LOCTEXT("FossilSkullRaptor","벨로키랍토르 머리뼈"), LOCTEXT("FossilSkullRaptorHint","커다란 눈구멍에서 날쌘 눈빛이 느껴져요."), TEXT("FossilSkullRaptor"), {0,0}, 340, true},
        {FossilSkullTricera, 5, LOCTEXT("FossilSkullTricera","트리케라톱스 머리뼈"), LOCTEXT("FossilSkullTriceraHint","뿔 세 개와 넓은 목 장식이 그대로예요."), TEXT("FossilSkullTricera"), {0,0}, 380, true},
        {FossilSkullPachy, 5, LOCTEXT("FossilSkullPachy","파키케팔로사우루스 머리뼈"), LOCTEXT("FossilSkullPachyHint","둥근 정수리가 헬멧처럼 두꺼워요."), TEXT("FossilSkullPachy"), {0,0}, 320, true},
        {FossilSkullPara, 5, LOCTEXT("FossilSkullPara","파라사우롤로푸스 머리뼈"), LOCTEXT("FossilSkullParaHint","긴 볏으로 나팔 같은 소리를 냈대요."), TEXT("FossilSkullPara"), {0,0}, 340, true},
        {FossilSkullAnkylo, 5, LOCTEXT("FossilSkullAnkylo","안킬로사우루스 머리뼈"), LOCTEXT("FossilSkullAnkyloHint","머리까지 오돌토돌한 갑옷을 둘렀어요."), TEXT("FossilSkullAnkylo"), {0,0}, 340, true},
        {FossilSkullBrachio, 5, LOCTEXT("FossilSkullBrachio","브라키오사우루스 머리뼈"), LOCTEXT("FossilSkullBrachioHint","높은 나무의 잎을 훑어 먹던 이빨이에요."), TEXT("FossilSkullBrachio"), {0,0}, 400, true},
        {PlushApple, 10, LOCTEXT("PlushApple","사과 인형"), LOCTEXT("PlushAppleHint","꼭 안으면 사과 향이 날 것 같아요."), TEXT("PlushApple"), {1,1}, 260, false, EGroup::Exhibit},
        {AppleBasket, 10, LOCTEXT("AppleBasket","사과 바구니"), LOCTEXT("AppleBasketHint","갓 딴 사과를 소복하게 담았어요."), TEXT("AppleBasket"), {1,1}, 180, false, EGroup::Exhibit},
        {AppleCart, 10, LOCTEXT("AppleCart","사과 수레"), LOCTEXT("AppleCartHint","과수원에서 끌고 온 작은 나무 수레."), TEXT("AppleCart"), {2,1}, 210, false, EGroup::Exhibit},
        {PlushKoi, 10, LOCTEXT("PlushKoi","비단잉어 인형"), LOCTEXT("PlushKoiHint","물에 젖지 않는 폭신한 비단잉어."), TEXT("PlushKoi"), {1,1}, 320, false, EGroup::Exhibit},
        {PlushWhale, 10, LOCTEXT("PlushWhale","고래 인형"), LOCTEXT("PlushWhaleHint","기대어 앉으면 파도 소리가 들려요."), TEXT("PlushWhale"), {2,1}, 480, false, EGroup::Exhibit},
        {FishBowl, 10, LOCTEXT("FishBowl","동그란 어항"), LOCTEXT("FishBowlHint","작은 물고기가 하루 종일 산책해요."), TEXT("FishBowl"), {1,1}, 260, false, EGroup::Exhibit},
        {PlushRex, 10, LOCTEXT("PlushRex","아기 공룡 인형"), LOCTEXT("PlushRexHint","짧은 팔로도 열심히 안아 줘요."), TEXT("PlushRex"), {1,1}, 340, false, EGroup::Exhibit},
        {PlushLongneck, 10, LOCTEXT("PlushLongneck","긴목공룡 인형"), LOCTEXT("PlushLongneckHint","긴 목에 목도리를 둘러 주고 싶어요."), TEXT("PlushLongneck"), {2,1}, 520, false, EGroup::Exhibit},
        {HornSkull, 10, LOCTEXT("HornSkull","세뿔공룡 머리뼈"), LOCTEXT("HornSkullHint","뿔 세 개가 늠름한 커다란 모형이에요."), TEXT("HornSkull"), {2,2}, 460, false, EGroup::Exhibit},
        {BonesBrachio, 10, LOCTEXT("BonesBrachio","브라키오사우루스 골격 모형"), LOCTEXT("BonesBrachioHint","천장까지 닿을 듯한 목이에요."), TEXT("BonesBrachio"), {2,1}, 220, false, EGroup::Exhibit},
        {BonesRex, 10, LOCTEXT("BonesRex","티라노사우루스 골격 모형"), LOCTEXT("BonesRexHint","작은 앞발과 커다란 턱을 비교해 봐요."), TEXT("BonesRex"), {2,1}, 220, false, EGroup::Exhibit},
        {BonesMammoth, 10, LOCTEXT("BonesMammoth","매머드 골격 모형"), LOCTEXT("BonesMammothHint","상아가 초승달처럼 휘었어요."), TEXT("BonesMammoth"), {2,1}, 220, false, EGroup::Exhibit},
        {BonesTricera, 10, LOCTEXT("BonesTricera","트리케라톱스 골격 모형"), LOCTEXT("BonesTriceraHint","뿔이 세 개나 달렸어요."), TEXT("BonesTricera"), {2,1}, 220, false, EGroup::Exhibit},
        {BonesStego, 10, LOCTEXT("BonesStego","스테고사우루스 골격 모형"), LOCTEXT("BonesStegoHint","등에 나뭇잎처럼 골판이 돋았어요."), TEXT("BonesStego"), {2,1}, 220, false, EGroup::Exhibit},
        {BonesRaptor, 10, LOCTEXT("BonesRaptor","벨로키랍토르 골격 모형"), LOCTEXT("BonesRaptorHint","날렵한 꼬리로 균형을 잡아요."), TEXT("BonesRaptor"), {2,1}, 220, false, EGroup::Exhibit},
        {RiverTrout, 10, LOCTEXT("RiverTrout","무지개송어 전시대"), LOCTEXT("RiverTroutHint","옆구리에 분홍빛 띠가 흘러요."), TEXT("RiverTrout"), {1,1}, 240, false, EGroup::Exhibit},
        {RiverCatfish, 10, LOCTEXT("RiverCatfish","메기 전시대"), LOCTEXT("RiverCatfishHint","수염으로 강바닥을 살펴요."), TEXT("RiverCatfish"), {1,1}, 240, false, EGroup::Exhibit},
        {RiverPerch, 10, LOCTEXT("RiverPerch","농어과 퍼치 전시대"), LOCTEXT("RiverPerchHint","세로 줄무늬가 또렷해요."), TEXT("RiverPerch"), {1,1}, 240, false, EGroup::Exhibit},
        {RiverPike, 10, LOCTEXT("RiverPike","강꼬치고기 전시대"), LOCTEXT("RiverPikeHint","주둥이가 길고 납작해요."), TEXT("RiverPike"), {1,1}, 240, false, EGroup::Exhibit},
        {RiverGoldfish, 10, LOCTEXT("RiverGoldfish","금붕어 전시대"), LOCTEXT("RiverGoldfishHint","꼬리가 꽃잎처럼 펼쳐져요."), TEXT("RiverGoldfish"), {1,1}, 240, false, EGroup::Exhibit},
        {RiverGuppy, 10, LOCTEXT("RiverGuppy","구피 전시대"), LOCTEXT("RiverGuppyHint","작은 몸에 화려한 꼬리를 달았어요."), TEXT("RiverGuppy"), {1,1}, 240, false, EGroup::Exhibit},
        {RiverBluegill, 10, LOCTEXT("RiverBluegill","블루길 전시대"), LOCTEXT("RiverBluegillHint","아가미 뒤쪽에 짙은 점이 있어요."), TEXT("RiverBluegill"), {1,1}, 240, false, EGroup::Exhibit},
        {RiverLoach, 10, LOCTEXT("RiverLoach","미꾸라지 전시대"), LOCTEXT("RiverLoachHint","길쭉한 몸으로 자갈 틈에 숨어요."), TEXT("RiverLoach"), {1,1}, 240, false, EGroup::Exhibit},
        {DollRabbit, 10, LOCTEXT("DollRabbit","리본 토끼 인형"), LOCTEXT("DollRabbitHint","분홍 리본을 달고 기다려요."), TEXT("DollRabbit"), {1,1}, 310, false, EGroup::Exhibit},
        {DollMiso, 10, LOCTEXT("DollMiso","미소 인형"), LOCTEXT("DollMisoHint","고양이 귀가 쫑긋해요."), TEXT("DollMiso"), {1,1}, 310, false, EGroup::Exhibit},
        {DollNari, 10, LOCTEXT("DollNari","나리 인형"), LOCTEXT("DollNariHint","긴 귀까지 폭신해요."), TEXT("DollNari"), {1,1}, 310, false, EGroup::Exhibit},
        {DollToto, 10, LOCTEXT("DollToto","토토 인형"), LOCTEXT("DollTotoHint","안아도 차갑지 않은 로봇이에요."), TEXT("DollToto"), {1,1}, 310, false, EGroup::Exhibit},
        {DollBomi, 10, LOCTEXT("DollBomi","보미 인형"), LOCTEXT("DollBomiHint","꿀벌 친구의 작은 분신이에요."), TEXT("DollBomi"), {1,1}, 310, false, EGroup::Exhibit},
        {DollLumi, 10, LOCTEXT("DollLumi","루미 인형"), LOCTEXT("DollLumiHint","나비 날개를 곱게 폈어요."), TEXT("DollLumi"), {1,1}, 310, false, EGroup::Exhibit},
        {DollDuri, 10, LOCTEXT("DollDuri","두리 인형"), LOCTEXT("DollDuriHint","두리번거리는 미어캣이에요."), TEXT("DollDuri"), {1,1}, 310, false, EGroup::Exhibit},
        {DollBeodeul, 10, LOCTEXT("DollBeodeul","버들 인형"), LOCTEXT("DollBeodeulHint","박물관을 지키는 작은 비버예요."), TEXT("DollBeodeul"), {1,1}, 310, false, EGroup::Exhibit},
        {DollBogeul, 10, LOCTEXT("DollBogeul","보글 인형"), LOCTEXT("DollBogeulHint","곱슬곱슬한 털이 매력이에요."), TEXT("DollBogeul"), {1,1}, 310, false, EGroup::Exhibit},
        {DollSyami, 10, LOCTEXT("DollSyami","샤미 인형"), LOCTEXT("DollSyamiHint","샴고양이의 얼굴을 꼭 닮았어요."), TEXT("DollSyami"), {1,1}, 310, false, EGroup::Exhibit},
        {CuratorDesk, 10, LOCTEXT("CuratorDesk","학예사의 책상"), LOCTEXT("CuratorDeskHint","발굴 기록을 펼쳐 뒀어요."), TEXT("CuratorDesk"), {2,1}, 200, false, EGroup::Exhibit},
        {RockCase, 10, LOCTEXT("RockCase","광물 진열장"), LOCTEXT("RockCaseHint","빛깔이 다른 결정을 모았어요."), TEXT("RockCase"), {2,1}, 200, false, EGroup::Exhibit},
        {ReadingSeat, 10, LOCTEXT("ReadingSeat","관람용 벤치"), LOCTEXT("ReadingSeatHint","전시실 사이에 놓기 좋아요."), TEXT("ReadingSeat"), {2,1}, 200, false, EGroup::Exhibit},
        {SpecimenRack, 10, LOCTEXT("SpecimenRack","표본 책장"), LOCTEXT("SpecimenRackHint","표본과 도감이 가득해요."), TEXT("SpecimenRack"), {2,1}, 200, false, EGroup::Exhibit},
        {BonesSpino, 10, LOCTEXT("BonesSpino","스피노사우루스 골격 모형"), LOCTEXT("BonesSpinoHint","등에 커다란 돛을 달았어요."), TEXT("BonesSpino"), {2,1}, 220, false, EGroup::Exhibit},
        {BonesAnkylo, 10, LOCTEXT("BonesAnkylo","안킬로사우루스 골격 모형"), LOCTEXT("BonesAnkyloHint","꼬리 끝의 곤봉이 묵직해요."), TEXT("BonesAnkylo"), {2,1}, 220, false, EGroup::Exhibit},
        {BonesPara, 10, LOCTEXT("BonesPara","파라사우롤로푸스 골격 모형"), LOCTEXT("BonesParaHint","뒤로 뻗은 볏이 멋져요."), TEXT("BonesPara"), {2,1}, 220, false, EGroup::Exhibit},
        {BonesPachy, 10, LOCTEXT("BonesPachy","파키케팔로사우루스 골격 모형"), LOCTEXT("BonesPachyHint","단단한 머리로 힘을 겨뤘대요."), TEXT("BonesPachy"), {2,1}, 220, false, EGroup::Exhibit},
        {BonesPtera, 10, LOCTEXT("BonesPtera","프테라노돈 골격 모형"), LOCTEXT("BonesPteraHint","얇은 뼈로 하늘을 날았어요."), TEXT("BonesPtera"), {2,1}, 220, false, EGroup::Exhibit},
        {BonesPlesio, 10, LOCTEXT("BonesPlesio","플레시오사우루스 골격 모형"), LOCTEXT("BonesPlesioHint","네 지느러미로 바다를 헤엄쳤어요."), TEXT("BonesPlesio"), {2,1}, 220, false, EGroup::Exhibit},
        {Snowflake, 10, LOCTEXT("Snowflake","눈꽃"), LOCTEXT("SnowflakeHint","여섯 갈래 끝에 겨울빛이 맺혔어요."), TEXT("Snowflake"), {0,0}, 0, true},
        {Petal, 10, LOCTEXT("Petal","벚꽃 꽃잎"), LOCTEXT("PetalHint","바람을 타고 살랑살랑 내려온 봄의 편지예요."), TEXT("Petal"), {0,0}, 0, true},
        {Ember, 10, LOCTEXT("Ember","불꽃 그을음"), LOCTEXT("EmberHint","여름밤 불꽃놀이 끝에 남은 작은 별이에요."), TEXT("Ember"), {0,0}, 0, true},
        {MapleLeaf, 10, LOCTEXT("MapleLeaf","단풍잎"), LOCTEXT("MapleLeafHint","손바닥을 닮은 잎이 곱게 물들었어요."), TEXT("MapleLeaf"), {0,0}, 0, true},
        {GinkgoLeaf, 10, LOCTEXT("GinkgoLeaf","은행잎"), LOCTEXT("GinkgoLeafHint","가을바람을 부르는 노란 부채예요."), TEXT("GinkgoLeaf"), {0,0}, 0, true},
        {RhinoBeetle, 10, LOCTEXT("RhinoBeetle","장수풍뎅이"), LOCTEXT("RhinoBeetleHint","힘센 뿔로 나뭇가지도 거뜬히 들어 올려요."), TEXT("RhinoBeetle"), {0,0}, 0, true},
        {StagBeetle, 10, LOCTEXT("StagBeetle","톱사슴벌레"), LOCTEXT("StagBeetleHint","굽은 큰턱에 톱니가 나란히 돋았어요."), TEXT("StagBeetle"), {0,0}, 0, true},
        {LonghornBeetle, 10, LOCTEXT("LonghornBeetle","하늘소"), LOCTEXT("LonghornBeetleHint","몸보다 긴 더듬이로 주변을 살펴요."), TEXT("LonghornBeetle"), {0,0}, 0, true},
        {JewelBeetle, 10, LOCTEXT("JewelBeetle","비단벌레"), LOCTEXT("JewelBeetleHint","초록빛 날개에 붉은 줄무늬가 반짝여요."), TEXT("JewelBeetle"), {0,0}, 0, true},
        {FlowerBeetle, 10, LOCTEXT("FlowerBeetle","풍이"), LOCTEXT("FlowerBeetleHint","달콤한 꽃향기를 따라 날아왔어요."), TEXT("FlowerBeetle"), {0,0}, 0, true}
    };
    return MakeArrayView(Items);
}

const FTownItemSpec* TownItems::Find(FName Item)
{
    for (const auto& Spec : Catalog())
        if (Spec.Id == Item) return &Spec;
    return nullptr;
}

TConstArrayView<FName> TownItems::Furniture(ETownFurnitureGroup Group)
{
    static const auto Sections=[]()
    {
        TArray<TArray<FName>> Result;
        Result.SetNum(int32(EGroup::Count));
        for (const auto& Spec : Catalog())
        {
            if (!Spec.IsFurniture()) continue;
            Result[0].Add(Spec.Id);
            if (Spec.Group>EGroup::All && Spec.Group<EGroup::Count) Result[int32(Spec.Group)].Add(Spec.Id);
        }
        return Result;
    }();
    if (Group>=EGroup::Count) return {};
    return Sections[int32(Group)];
}

FText TownItems::GroupName(ETownFurnitureGroup Group)
{
    switch (Group)
    {
    case EGroup::All: return LOCTEXT("GroupAll","전체 가구");
    case EGroup::Seat: return LOCTEXT("GroupSeat","의자와 소파");
    case EGroup::Table: return LOCTEXT("GroupTable","침대와 탁자");
    case EGroup::Storage: return LOCTEXT("GroupStorage","수납과 작업");
    case EGroup::Lighting: return LOCTEXT("GroupLighting","조명과 장식");
    case EGroup::Kitchen: return LOCTEXT("GroupKitchen","주방과 카페");
    case EGroup::Bath: return LOCTEXT("GroupBath","욕실과 생활");
    case EGroup::Hobby: return LOCTEXT("GroupHobby","음악과 취미");
    case EGroup::Garden: return LOCTEXT("GroupGarden","정원과 마을");
    case EGroup::Exhibit: return LOCTEXT("GroupExhibit","인형과 전시");
    default: return FText::GetEmpty();
    }
}

bool TownItems::IsPickup(FName Item)
{
    const auto* Spec = Find(Item);
    return Spec && Item != Rod && !Spec->IsFurniture();
}

bool TownItems::IsFruit(FName Item)
{
    return Find(Item) && Item.ToString().StartsWith(TEXT("Fruit."));
}

bool TownItems::IsFossil(FName Item)
{
    return Find(Item) && Item.ToString().StartsWith(TEXT("Fossil."));
}

FName TownItems::Bite(bool bSea,uint32 Roll)
{
    uint32 All=0;
    for (const auto& Spec : Catalog()) if (Spec.Bites && Spec.bSea==bSea) All+=Spec.Bites;
    Roll%=FMath::Max(1u,All);
    for (const auto& Spec : Catalog())
    {
        if (!Spec.Bites || Spec.bSea!=bSea) continue;
        if (Roll<uint32(Spec.Bites)) return Spec.Id;
        Roll-=Spec.Bites;
    }
    return NAME_None;
}
#undef LOCTEXT_NAMESPACE
