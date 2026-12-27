// Homes put together by rule: a floor plan, a style and a number are enough, the furniture finds
// its own place. Only sums, nothing of the game itself. Included by SmartRooms.inl.

// ------------------------------------------------------------- what walls and floors are made of

enum {
	T_PLASTER, T_PLASTER_ROUGH, T_CREAM, T_WHITE, T_STAINED, T_PEELING,
	T_DAMP, T_GREY_DAMP, T_SMEARED, T_BOARDS, T_JETTY, T_STUCCO_PINK,
	T_STUCCO, T_PINK_WASH, T_DECO, T_BANK_BLUE, T_BANK_GREEN, T_BANK_DADO,
	T_DAMASK, T_TRIM_CREAM, T_TRIM_BLUE, T_TRIM_GREEN, T_ABSTRACT, T_GOTHIC,
	T_LIBRARY, T_PANEL_ORANGE, T_PANEL_DARK, T_PANEL_MAPLE, T_CHEVRON, T_CORK,
	T_CIRCLES, T_TILE_WHITE, T_TILE_GREY, T_TILE_AQUA, T_TILE_BLUE, T_TILE_GREEN,
	T_TILE_SUBWAY, T_TILE_ROSE, T_PARQUET, T_PARQUET_RED, T_FLOORBOARDS, T_PLANKS,
	T_CONCRETE, T_FILTHY, T_OLD_TILES, T_LINO, T_CHECK_PEACH, T_CHECK_BLACK,
	T_CHECK_GREEN, T_PATCH_PEACH, T_COFFEE, T_TERRACOTTA, T_MOSAIC, T_MARBLE_BLUE,
	T_MARBLE_ROSE, T_MARBLE_WHITE, T_MARBLE_HALL, T_MARBLE_BLACK, T_CARPET_GOLD, T_CARPET_CREAM,
	T_CARPET_BLUE, T_CARPET_GREY, T_CARPET_DARK, T_CARPET_PINK, T_CARPET_RED, T_CEILING,
	T_CEILING_CLEAN, T_CEILING_ROT, T_CEILING_FINE, T_CUPBOARD, T_CABINET, T_PALE_WOOD,
	T_ROSEWOOD, T_WOOD, T_WALNUT, T_SAPELE, T_CHROME, T_DOOR_WHITE,
	T_DOOR_OLD, T_DOOR_BROWN, T_FRONT_BARS, T_FRONT_GRAFFITI, T_FRONT_SHACK, T_FRONT_PINK,
	T_FRONT_BLIND, T_FRONT_STEEL, T_FRONT_DECO, T_FRONT_ARCH, T_FRONT_GLASS, T_FRONT_HOTEL,
	T_FRONT_VILLA, T_PANE_OLD, T_PANE_BARS, T_PANE_HAVANA, T_PANE_MOTEL, T_PANE_SASH,
	T_PANE_ROOM, T_PANE_BLUE, T_PANE_CURTAIN, T_PANE_TALL, T_PANE_VILLA, T_PANE_MANSION,
	T_RUG_INDIAN, T_RUG_PERSIAN, T_RUG_RED, T_RUG_BLOCKS, T_ART_BLOCKS, T_ART_CLOTH,
	T_ART_BEACH, T_ART_LADY, T_ART_DECO,
	// where people work
	T_OFFICE_CARPET, T_OFFICE_GREEN, T_CEILING_TILES, T_WARE_BLUE, T_WARE_METAL,
	T_WARE_CONCRETE, T_BRICK_GREY, T_BRICK_RED, T_PRINT_WALL, T_DUSTY_FLOOR,
	T_CORRUGATED, T_METAL_WHITE, T_METAL, T_SHOP_WALL, T_SHOP_TILE,
	T_CAFE_TILE, T_GOODS_DRUGS, T_GOODS_CREAMS, T_GOODS_BOTTLES, T_GOODS_SHOES,
	T_GOODS_TOPS, T_GOODS_SHIRTS, T_GOODS_RECORDS, T_GOODS_SLEEVES, T_GOODS_BOOKS,
	T_GOODS_TRAVEL, T_GOODS_OLD_BOOKS, T_GOODS_FRUIT, T_GOODS_FREEZER, T_GOODS_STUFF,
	T_SCREENS, T_COMPUTER, T_PINBOARD, T_TOOL_WALL, T_POSTER_GIRLS,
	T_POSTER_FILM, T_POSTER_SHIP, T_POSTER_BAND, T_POSTER_BURGER, T_POSTER_PIZZA,
	T_POSTER_MENU, T_FRONT_SKY, T_FRONT_SKY2, T_FRONT_GREEN, T_FRONT_POSH,
	T_FRONT_POSH2, T_FRONT_MARINA, T_FRONT_DOUBLE, T_FRONT_ENTRY, T_FRONT_ENTRY2,
	T_FRONT_PILLARS, T_FRONT_KEEP_CLEAR, T_FRONT_ROLLER, T_FRONT_LOADING, T_FRONT_SLATS,
	T_FRONT_DARK, T_FRONT_GARAGE, T_FRONT_BLUE, T_FRONT_WORKS, T_FRONT_METAL, T_FRONT_SHOP,
	T_FRONT_SHOP_OLD, T_FRONT_DINER, T_FRONT_PINK_SHOP, T_FRONT_CORNER, T_FRONT_BIKER,
	T_FRONT_HAITI, T_FRONT_PLANKS, T_FRONT_LETTERS, T_FRONT_PATIO, T_FRONT_GRILLE, T_FRONT_CURVES,
	T_FRONT_MARBLE, T_FRONT_LOUVRE, T_FRONT_NOTICE, T_FRONT_LATTICE, T_FRONT_LOBBY,
	T_FRONT_LOBBY_GREEN, T_FRONT_HANDLES, T_FRONT_WINDOWS, T_FRONT_METAL_BLUE, T_FRONT_VENTS,
	T_FRONT_SERVICE, T_FRONT_YARD, T_FRONT_RED,
	T_FRONT_SLIDING, T_FRONT_BLACK, T_FRONT_BRONZE, T_FRONT_PORCH, T_FRONT_FOLDING, T_FRONT_ORANGE,
	NUM_HOME_TEX
};

static const RoomTex homeTex[NUM_HOME_TEX] = {
	{ "kb_plaster_wal_256", "hi_cutbnkvault", 2.5f, 2.5f },
	{ "plaster256i", "dt_egg1", 2.5f, 2.5f },
	{ "hotelcream", "xrefhotels", 2.0f, 2.0f },
	{ "white64", "dynsigns", 1.0f, 1.0f },
	{ "mp_dirtywall_256", "hav_health", 3.0f, 0.0f },
	{ "greenwall256", "ci_studio6", 3.4f, 0.0f },
	{ "dt_ammu_wall3", "dt_ammu3", 3.0f, 0.0f },
	{ "greywallb02_128", "cl_ext1", 2.8f, 0.0f },
	{ "lightwallba256", "ocmiamistrip5", 3.0f, 0.0f },
	{ "fucked_boards128", "haitcont", 1.6f, 1.6f },
	{ "jettyfloor02", "mallcarpark", 1.0f, 1.0f },
	{ "man_stucco_pink_256", "man_grnds_kb", 3.0f, 0.0f },
	{ "man_stucco_white2_256", "mansion_new", 3.0f, 0.0f },
	{ "pinkwallac256", "wshxrefhirise", 3.4f, 0.0f },
	{ "decowall3256", "nbdecoshop03", 3.0f, 0.0f },
	{ "bank_wall3", "hi_cutbnkrecpt", 2.8f, 0.0f },
	{ "bank_wall5", "hi_cutbnkmain3", 2.6f, 0.0f },
	{ "bank_wall1", "hi_cutpropy", 2.8f, 0.0f },
	{ "ph_wal_temp_256", "intstairod", 2.6f, 0.0f },
	{ "spad_tile6b_256", "spad_main", 2.0f, 0.0f },
	{ "spad_tile6c_256", "spad_main", 2.0f, 0.0f },
	{ "spad_tile6d_256", "spad_main", 2.0f, 0.0f },
	{ "nt_wallp1", "hotelroomint", 2.2f, 2.2f },
	{ "man_wallpaper_128", "man_twr", 0.9f, 0.9f },
	{ "est_library_wall", "man_hall", 3.0f, 0.0f },
	{ "kbwood_panel9e_256", "hi_cutlaw2", 2.4f, 0.0f },
	{ "kbwood_panel6_256", "hi_cutint1", 2.4f, 0.0f },
	{ "kbwood_panel9_256", "hi_cutintprops", 1.6f, 0.0f },
	{ "nt_woodwall1", "hot_mobint", 1.3f, 1.3f },
	{ "chipboard_256", "buildsite", 2.0f, 2.0f },
	{ "recordwall_04", "ml_tuneless", 2.0f, 2.0f },
	{ "swimpoolbtm1_128", "scarinterior", 1.2f, 1.2f },
	{ "mp_cleantiles2_256", "nbt_mansionbase01", 1.2f, 1.2f },
	{ "mp_cleantiles3_256", "spad_main", 1.2f, 1.2f },
	{ "foodwall02", "mall_props", 1.2f, 1.2f },
	{ "foodwall03", "ml_clothes", 1.2f, 1.2f },
	{ "bow_sub_walltiles", "newbuilding01", 1.6f, 1.6f },
	{ "tilered", "nbt_mansionbase01", 1.0f, 1.0f },
	{ "woodfloor1128", "philinter", 1.4f, 1.4f },
	{ "bbar_floor1", "bb_barroom", 1.4f, 1.4f },
	{ "dt_floorboards3", "dt_ammu3", 1.8f, 1.8f },
	{ "planks01", "landjump", 1.6f, 1.6f },
	{ "concretemanky", "benchm", 2.5f, 2.5f },
	{ "was_scrpyd_floor_hangar", "boathouse", 3.0f, 3.0f },
	{ "floor", "hot_mobint", 1.6f, 1.6f },
	{ "linoleum_128", "hi_cutbnkvault", 1.2f, 1.2f },
	{ "mallfloor6", "chairsntable", 1.0f, 1.0f },
	{ "dinerfloor01_128", "nbt_pizzaplace", 1.2f, 1.2f },
	{ "mans_tile_256", "nbt_hotel03", 2.0f, 2.0f },
	{ "mallfloor3", "washnewbuild1", 1.6f, 1.6f },
	{ "cof_floor1", "cofshopint", 1.6f, 1.6f },
	{ "terracotatiles", "star1", 1.2f, 1.2f },
	{ "est_mosaic", "nbt_mansion01", 2.4f, 2.4f },
	{ "nt_floor1", "hotelroomint", 1.2f, 1.2f },
	{ "marbletile5", "hai_carshowint", 1.8f, 1.8f },
	{ "kb_plain_marble3", "htlpoolbase", 2.4f, 2.4f },
	{ "est_hall_marblefloor", "nbt_mansion01", 2.4f, 2.4f },
	{ "marbletiletest", "hi_cutclubbar", 2.0f, 2.0f },
	{ "carpet_gold_256", "jwlr", 2.0f, 2.0f },
	{ "mansion_cream_carpet_256", "hi_cutsdrm_1", 1.6f, 1.6f },
	{ "carpet_blue_256", "ml_tuneless", 1.6f, 1.6f },
	{ "grey_carpet_256", "mainclub2", 1.8f, 1.8f },
	{ "darkgrey_carpet_256", "hi_cutcluboffice", 1.6f, 1.6f },
	{ "pink_carpet_256", "hi_cutclwaltst", 1.6f, 1.6f },
	{ "mansion_red_carpet_256", "man_hall_2", 1.8f, 1.8f },
	{ "washapartwall1_256", "nbt_hotel05", 3.0f, 3.0f },
	{ "ceiling_256", "hi_cutbnkvault", 3.0f, 3.0f },
	{ "backstageceiling1_128", "bridge", 2.5f, 2.5f },
	{ "est_hall_ceiling", "nbt_mansion01", 2.5f, 2.5f },
	{ "drawers1_128", "scarinterior", 0.8f, 0.0f },
	{ "woodcabinet01_128", "recstudio", 0.8f, 0.0f },
	{ "birch_veneer_256", "recstudio2", 1.2f, 1.2f },
	{ "wood01", "swimupbar", 1.0f, 1.0f },
	{ "wood02", "woodpanels", 1.0f, 1.0f },
	{ "sapele_veneerdark_256", "hi_cutsdrm_2", 1.5f, 1.5f },
	{ "sapele_veneer_256", "scarinterior", 1.5f, 1.5f },
	{ "gen_chrome", "satdish", 1.0f, 1.0f },
	{ "hotelrmdr128", "mannewdoors", 1.1f, 0.0f },
	{ "intwooddoor2", "intstairod", 1.1f, 0.0f },
	{ "interiordoor1_256", "hi_cutint1", 1.1f, 0.0f },
	{ "hatdr256hi", "hai_hoj", 1.0f, 1.0f },
	{ "bow_door_graffiti_128", "gangshop", 1.0f, 1.0f },
	{ "wooddoorfront1_256", "stilty", 1.0f, 1.0f },
	{ "pinkhousedoor128", "starbits22", 1.0f, 1.0f },
	{ "residentialdoor1_256", "nbt_mansion03", 1.0f, 1.0f },
	{ "alleydoor3", "cop_oceandrv", 1.0f, 1.0f },
	{ "decodoor1256", "wshxrefhirise", 1.0f, 1.0f },
	{ "resimexdoor1_256", "washbuild6", 1.0f, 1.0f },
	{ "decodoor2256", "newbuilding01", 1.0f, 1.0f },
	{ "achoteldoor1256", "bank_ext_int", 1.0f, 1.0f },
	{ "door1", "star2", 1.0f, 1.0f },
	{ "alleywin2", "lh_taxi", 1.0f, 1.0f },
	{ "alleywin1", "lh_taxi", 1.0f, 1.0f },
	{ "alleywin4", "lhcabby", 1.0f, 1.0f },
	{ "residentialwin2_256", "scarinterior", 1.0f, 1.0f },
	{ "resimexwin4_256", "wshxrefhse", 1.0f, 1.0f },
	{ "residentialwin1_256", "scarinterior", 1.0f, 1.0f },
	{ "hotelwin2_256", "washotel2", 1.0f, 1.0f },
	{ "jewbuildwin2_256", "washbuild5", 1.0f, 1.0f },
	{ "dt_greenwindow", "dt_modern1", 1.0f, 1.0f },
	{ "decowindow1_2256", "nbt_mansion01", 1.0f, 1.0f },
	{ "windowmansion4", "star4", 1.0f, 1.0f },
	{ "hotelrugac_128", "scarinterior", 1.6f, 0.0f },
	{ "lw_rug256", "hi_cutlaw1", 0.0f, 0.0f },
	{ "nt_rug1", "hotelroomint", 0.0f, 0.0f },
	{ "nt_rug2", "hi_cutintprops", 0.0f, 0.0f },
	{ "wal_hangin_128_256", "hi_cutmngof", 0.0f, 0.0f },
	{ "wal_hangin2_128_256", "hi_cutsdrm_1", 0.0f, 0.0f },
	{ "hotelpic2_128", "scarinterior", 0.0f, 0.0f },
	{ "ci_paint2", "ci_mansion1", 0.0f, 0.0f },
	{ "kb_deco_windo_256", "hi_cuthtlalp", 0.0f, 0.0f },
	{ "dts_elevator_carpet3", "dts_office", 1.6f, 1.6f },
	{ "cop_carpet2", "copdoorstuff", 1.6f, 1.6f },
	{ "bow_dryclean_ceiling", "deliint", 1.2f, 1.2f },
	{ "warewall1", "docks", 4.0f, 0.0f },
	{ "warewall2", "docks", 2.4f, 2.4f },
	{ "concretewall22_256", "docksb", 4.0f, 4.0f },
	{ "brickgrey", "washrestone", 2.0f, 2.0f },
	{ "pw_bricks1", "lh_pwbuild1", 1.6f, 1.6f },
	{ "pw_wallbase", "lh_pwbuild1", 3.0f, 0.0f },
	{ "dustyconcrete128", "dt_cunt2", 3.0f, 3.0f },
	{ "corrugated2", "docklight", 1.6f, 1.6f },
	{ "airportmetalwall256", "lh_taxi", 3.0f, 3.0f },
	{ "metal1_128", "roadsign", 1.0f, 1.0f },
	{ "mallwallnew256", "washmallnew", 3.0f, 0.0f },
	{ "kb_shop_tile_256", "pharmacyint", 2.0f, 2.0f },
	{ "cof_tile1", "cofshopint", 2.0f, 2.0f },
	{ "drugs4gz", "pharmacyint", 2.0f, 0.0f },
	{ "drugs5gz", "pharmacyint", 2.0f, 0.0f },
	{ "drugs1gz", "pharmacyint", 2.0f, 0.0f },
	{ "shoes_128", "dts_shops1", 1.6f, 0.0f },
	{ "ml_clothes1", "ml_clothes", 0.0f, 0.0f },
	{ "ml_clothes2", "ml_clothes", 0.0f, 0.0f },
	{ "recordwall_03", "ml_tuneless", 2.0f, 0.0f },
	{ "recordwall_01", "ml_tuneless", 2.0f, 0.0f },
	{ "ml_bookbacks1", "ml_books", 1.2f, 0.0f },
	{ "ml_bookbacks2", "ml_tuneless", 1.2f, 0.0f },
	{ "ml_books1", "ml_books", 1.6f, 0.0f },
	{ "shop_veg_1_256", "seveneleven", 2.0f, 0.0f },
	{ "shop_frzr_1_256", "seveneleven", 2.0f, 0.0f },
	{ "bow_drug_products", "chem2", 2.0f, 0.0f },
	{ "man_monitors_128", "man_props", 0.9f, 0.0f },
	{ "monitors_128", "recstudio", 0.0f, 0.0f },
	{ "cop_notice", "copdoorstuff", 0.0f, 0.0f },
	{ "toolwall1", "lh_garagebits", 1.2f, 0.0f },
	{ "pw_poster2", "lh_pwinterior", 0.0f, 0.0f },
	{ "filmposter2_64", "philinter", 0.0f, 0.0f },
	{ "hot_poster1", "hotelroomint", 0.0f, 0.0f },
	{ "bandposter1_64", "philinter", 0.0f, 0.0f },
	{ "food11", "foodcourt", 0.0f, 0.0f },
	{ "food04", "foodcourt", 0.0f, 0.0f },
	{ "food03", "foodcourt", 0.0f, 0.0f },
	{ "dt_scyscrap_door1", "shipthisgamenow", 1.0f, 1.0f },
	{ "dt_scyscrap_door2", "dt_hole_build", 1.0f, 1.0f },
	{ "dt_greendoor", "dt_modern1", 1.0f, 1.0f },
	{ "dt_posh_hotel_door1", "dt_hospital", 1.0f, 1.0f },
	{ "dt_posh_hotel_door2", "dts_copshop", 1.0f, 1.0f },
	{ "marinadoor1_256", "nbthotel08", 1.0f, 1.0f },
	{ "achoteldoor2256", "washnewbuild1", 1.0f, 1.0f },
	{ "poshentrance2_256", "washbuild15", 1.0f, 1.0f },
	{ "poshentrance1_256", "washmiamistrip3", 1.0f, 1.0f },
	{ "firestation_door_test", "dt_topshops50", 1.0f, 1.0f },
	{ "firestation_rollerdoor1", "dt_tall_build01", 1.0f, 1.0f },
	{ "firestation_rollerdoor2", "dt_egg1", 1.0f, 1.0f },
	{ "bow_loadingbaydoor", "nbtroofnext", 1.0f, 1.0f },
	{ "alleydoor7", "haitbuild41", 1.0f, 1.0f },
	{ "alleydoor8", "dt_cunt", 1.0f, 1.0f },
	{ "rollerdoor_128", "ocmiamistrip16", 1.0f, 1.0f },
	{ "alleydoorb256", "washmarina", 1.0f, 1.0f },
	{ "dt_ind_door", "dts_ground", 1.0f, 1.0f },
	{ "bow_abbmetaldoor", "washnewbuild6", 1.0f, 1.0f },
	{ "shopdoor1_256", "washmiamistrip2", 1.0f, 1.0f },
	{ "dirtshopdoorlhb256", "washmiamistrip3", 1.0f, 1.0f },
	{ "restauntdoor2_256", "washnewbuild6", 1.0f, 1.0f },
	{ "restpinkdoor", "ocmiamistrip9x", 1.0f, 1.0f },
	{ "walldooralley256", "littlhablk7", 1.0f, 1.0f },
	{ "bow_bar_entrance_door", "dts_shops1", 1.0f, 1.0f },
	{ "husdr", "hai_hoj", 1.0f, 1.0f },
	{ "peshutdr1256hi", "lhaithutn", 1.0f, 1.0f },
	{ "villagreen128256", "wshxrefhse2", 1.0f, 1.0f },
	{ "patio1", "starvillas01", 1.0f, 1.0f },
	{ "alleydoor6", "starvillas01", 1.0f, 1.0f },
	{ "hotel1", "od_bphq", 1.0f, 1.0f },
	{ "decodoor3_2256", "nbt_hotel03", 1.0f, 1.0f },
	{ "residentialdoor3_256", "nbtrooftop", 1.0f, 1.0f },
	{ "corporate1", "haitbuild41", 1.0f, 1.0f },
	{ "corporate2", "dk_houses", 1.0f, 1.0f },
	{ "corporate3", "nb_police", 1.0f, 1.0f },
	{ "corporate3green_128", "washnewbuild3", 1.0f, 1.0f },
	{ "sjmhot9", "haitbuildsea2", 1.0f, 1.0f },
	{ "carparkdoor1_256", "washmallpark", 1.0f, 1.0f },
	{ "int01_128", "wshxrefhirise", 1.0f, 1.0f },
	{ "alleydoor1", "cranes", 1.0f, 1.0f },
	{ "alleydoor2", "washsky1", 1.0f, 1.0f },
	{ "alleydoor11", "dockgrnd", 1.0f, 1.0f },
	{ "bow_hardware_door", "mcompounda1", 1.0f, 1.0f },
	{ "airportdoor1", "ap_build1", 1.0f, 1.0f },
	{ "airportdoor3", "airporterminal", 1.0f, 1.0f },
	{ "comdoor1_128", "ci_backlot", 1.0f, 1.0f },
	{ "porchdoorgreen1_128", "washbuild6", 1.0f, 1.0f },
	{ "chardoor1", "od_chariot", 1.0f, 1.0f },
	{ "malldoor01", "nbt_pizzaplace", 1.0f, 1.0f },
};

// ------------------------------------------------------------- furniture out of the game's models

struct Piece {
	const char *model;
	CVector lo, hi;           // the box it is cut out of
	float faces;              // degrees, 0 +x and 90 +y, the way its front looks in the model
	float across, deep, tall; // m, as it stands, seen from the front
	int flags;
};

enum {
	P_BED_TEAK, P_BED_PINE, P_BED_MODERN, P_NIGHT_TABLE,
	P_SOFA_LEATHER, P_SOFA_BLACK, P_SOFA_WHITE, P_SOFA_BEIGE, P_SOFA_LONG, P_SOFA_CLUB,
	P_CHAIR_LEATHER, P_CHAIR_BEIGE, P_CHAIR_TUBE, P_CHAIR_WING, P_CHAIR_OFFICE,
	P_COFFEE_RED, P_COFFEE_ROUND, P_COFFEE_GLASS, P_COFFEE_VASE,
	P_TV_BOARD, P_TV_RED, P_TV_STAND,
	P_TABLE_WOOD, P_TABLE_FOLDING, P_TABLE_CHECK, P_TABLE_BAR,
	P_DRAWERS, P_WARDROBE, P_CABINET, P_BOOKCASE, P_CHEST_WIDE, P_CHEST, P_DESK, P_SAFE, P_SIDE_TABLE, P_LAMP,
	P_CLOCK, P_COOKER, P_FRIDGE,
	P_YUCCA, P_PALM_POT, P_PALM_TALL,
	P_SHADE, P_FAN, P_CHANDELIER, P_WALL_LAMP, P_CURTAIN,
	P_BATTLE, P_NUDES, P_DESERT, P_HARPOON,
	P_TOWELS, P_TIGER, P_BOX, P_BOX_BIG, P_SACK, P_CRATE, P_TYRE, P_PIZZA, P_MAGAZINES, P_BIN, P_BENCH,
	// where people work
	P_TOOL_CABINET, P_RED_CABINET, P_RED_BOXES, P_TOOL_BOARD, P_PLANKS_UP,
	P_RAIL, P_RAIL_LOW, P_CLOTHES_TABLE, P_GLASS_CASE, P_TILL,
	P_SOFA_ORANGE, P_DESK_PAPERS, P_DESK_WHITE, P_FILES, P_AIRCON,
	P_TYPEWRITER, P_PHONE, P_TVS, P_STRIP, P_PRESS,
	P_VENDING, P_CAFE_TABLE, P_STOOL, P_COATS, P_GRILL,
	P_COLD, P_COFFEE_MAKER, P_GOLD_DISC, P_WALL_CLOCK, P_RECORD_BIN,
	P_POSTER_STAND, P_BOOK_STAND, P_BOOKS_LOW, P_JEWELS, P_WOODEN_BOX,
	P_PALLET, P_BARREL, P_BARREL_OLD, P_CARTON, P_AMMO_CRATES,
	P_CONE,
	P_FAN_BODY,
	NUM_PIECES
};

static const Piece pieces[NUM_PIECES] = {
	{ "scarinterior1", CVector(-4.64f, 0.74f, -1.46f), CVector(-2.16f, 3.03f, -0.03f), 0.0f, 2.29f, 2.48f, 1.43f, 0 },
	{ "ci_pornobed", CVector(-1.62f, -1.68f, -0.51f), CVector(1.53f, 1.67f, 0.49f), 315.0f, 1.80f, 2.60f, 1.00f, 0 },
	{ "nt_bed1_01", CVector(-0.90f, -1.49f, -0.32f), CVector(1.59f, 1.91f, 1.07f), 0.0f, 3.40f, 2.49f, 1.39f, 0 },
	{ "scarinterior1", CVector(-4.66f, 3.10f, -1.46f), CVector(-3.91f, 3.80f, -0.12f), 0.0f, 0.70f, 0.75f, 1.34f, THING_GLOWS },

	{ "man_scar_propv", CVector(-4.56f, 1.29f, -0.48f), CVector(-3.31f, 4.07f, 0.49f), 0.0f, 2.78f, 1.25f, 0.97f, 0 },
	{ "cl_bckrm_couchs", CVector(-0.96f, -0.40f, -0.42f), CVector(0.96f, 0.40f, 0.42f), 90.0f, 1.92f, 0.80f, 0.84f, 0 },
	{ "nt_couch_1", CVector(-0.51f, -1.58f, -0.38f), CVector(0.47f, 1.01f, 0.45f), 180.0f, 2.59f, 0.98f, 0.83f, 0 },
	{ "man_sdr_seating", CVector(-3.18f, -1.06f, -0.69f), CVector(0.51f, -0.09f, 0.11f), 90.0f, 3.69f, 0.97f, 0.80f, 0 },
	{ "man_sdr_seating", CVector(-3.63f, 3.03f, -0.69f), CVector(1.58f, 4.65f, 0.11f), 270.0f, 5.21f, 1.62f, 0.80f, 0 },
	{ "lw_roombitsbb", CVector(1.65f, -2.49f, 0.0f), CVector(2.49f, -0.51f, 1.05f), 180.0f, 1.98f, 0.84f, 1.05f, THING_BOTH },

	{ "man_scar_propv", CVector(-0.88f, -0.87f, -0.48f), CVector(0.87f, 0.88f, 0.48f), 90.0f, 1.25f, 1.20f, 0.96f, 0 },
	{ "man_sdr_seating", CVector(-4.92f, -1.16f, -0.69f), CVector(-3.73f, 0.04f, 0.11f), 45.0f, 0.95f, 0.95f, 0.80f, 0 },
	{ "nt_wassily1_02", CVector(-0.43f, -0.41f, -0.41f), CVector(0.43f, 0.41f, 0.41f), 90.0f, 0.86f, 0.82f, 0.82f, 0 },
	{ "lw_roombitsbb", CVector(-2.47f, -2.15f, 0.0f), CVector(-1.62f, -1.16f, 1.15f), 0.0f, 0.99f, 0.85f, 1.15f, THING_BOTH },
	{ "swivelchair_b", CVector(-0.30f, -0.34f, -0.46f), CVector(0.32f, 0.37f, 0.46f), 270.0f, 0.62f, 0.71f, 0.92f, 0 },

	{ "man_tablkb1", CVector(-0.58f, -0.71f, -0.22f), CVector(0.58f, 0.71f, 0.22f), 0.0f, 1.42f, 1.16f, 0.44f, 0 },
	{ "man_sdr_tables", CVector(-3.62f, 1.44f, -0.53f), CVector(-1.53f, 3.53f, -0.02f), 0.0f, 2.09f, 2.09f, 0.51f, THING_CLEAR },
	{ "man_sdr_tables", CVector(2.59f, -3.53f, 0.10f), CVector(3.62f, -1.97f, 0.53f), 0.0f, 1.56f, 1.03f, 0.43f, THING_CLEAR },
	{ "nt_wassily1_02", CVector(-0.87f, 1.99f, -0.43f), CVector(0.16f, 3.02f, 0.48f), 0.0f, 1.03f, 1.03f, 0.50f, THING_CLEAR },

	{ "scarinterior1", CVector(1.58f, 1.51f, -1.46f), CVector(2.37f, 3.95f, 0.38f), 180.0f, 2.44f, 0.79f, 1.40f, 0 },
	{ "man_sdr_tvstf", CVector(-0.43f, -0.71f, -0.24f), CVector(0.28f, 0.71f, 0.69f), 0.0f, 1.42f, 0.71f, 0.93f, THING_BOTH },
	{ "hot_drawers1_01", CVector(4.57f, -1.73f, 0.0f), CVector(5.82f, -0.62f, 1.33f), 243.0f, 1.10f, 0.95f, 1.33f, 0 },

	{ "ml_tartable", CVector(-0.95f, -1.02f, -0.57f), CVector(0.95f, 1.02f, 0.57f), 90.0f, 1.90f, 2.04f, 1.14f, 0 },
	{ "kb_chr_tbl_test", CVector(-1.42f, -1.82f, -0.48f), CVector(1.65f, 1.06f, 0.48f), 90.0f, 2.60f, 2.50f, 0.96f, 0 },
	{ "chairsntable", CVector(-1.16f, -1.06f, -0.48f), CVector(1.16f, 1.06f, 0.48f), 90.0f, 2.32f, 2.12f, 0.96f, 0 },
	// its reflection in a polished floor hangs below 0
	{ "htl_dco_chair03_dy", CVector(-1.10f, -1.25f, 0.0f), CVector(1.10f, 1.25f, 1.15f), 90.0f, 2.00f, 2.20f, 1.15f, THING_BOTH },

	{ "hot_drawers1_01", CVector(-0.72f, -0.29f, 0.0f), CVector(0.72f, 0.26f, 0.91f), 270.0f, 1.44f, 0.55f, 0.91f, 0 },
	{ "hot_drawers1_01", CVector(2.11f, -0.38f, 0.0f), CVector(3.55f, 0.24f, 2.36f), 270.0f, 1.44f, 0.62f, 2.36f, 0 },
	{ "scarinterior1", CVector(0.50f, 3.95f, -1.45f), CVector(1.15f, 4.39f, -0.44f), 270.0f, 0.65f, 0.44f, 1.01f, 0 },
	{ "lw_roombitsbb", CVector(-2.49f, -0.60f, 0.0f), CVector(-1.94f, 2.49f, 2.54f), 0.0f, 3.09f, 0.55f, 2.54f, THING_BOTH },
	{ "lw_roombitsb", CVector(1.62f, 1.70f, 0.0f), CVector(2.26f, 3.60f, 1.27f), 180.0f, 1.90f, 0.64f, 1.10f, 0 },
	{ "lw_roombitsb", CVector(-2.71f, 2.09f, 0.0f), CVector(-2.06f, 2.94f, 1.04f), 0.0f, 0.85f, 0.65f, 1.03f, 0 },
	{ "lw_officedesk01", CVector(-1.31f, -1.02f, -0.36f), CVector(1.31f, 1.02f, 0.36f), 270.0f, 2.62f, 1.40f, 0.72f, 0 },
	{ "man_safenew", CVector(-0.65f, -0.65f, -0.56f), CVector(0.65f, 0.65f, 0.56f), 135.0f, 0.92f, 0.92f, 1.12f, 0 },
	{ "man_sdr_tabls", CVector(2.45f, -0.48f, -0.29f), CVector(3.28f, 0.34f, 0.29f), 0.0f, 0.82f, 0.83f, 0.58f, THING_BOTH },
	{ "man_sdr_lamps", CVector(-3.22f, -0.15f, -0.44f), CVector(-2.60f, 0.47f, 0.44f), 0.0f, 0.62f, 0.62f, 0.88f, THING_GLOWS },

	{ "lw_roombitsc", CVector(-2.53f, 3.20f, 0.0f), CVector(-1.99f, 3.69f, 2.06f), 315.0f, 0.55f, 0.55f, 2.06f, 0 },
	{ "cooker1", CVector(-0.34f, -0.35f, -0.50f), CVector(0.34f, 0.35f, 1.14f), 90.0f, 0.68f, 0.70f, 1.64f, 0 },
	{ "lw_roombitsb", CVector(1.79f, -0.89f, -1.00f), CVector(2.21f, -0.25f, 0.02f), 180.0f, 0.64f, 0.42f, 1.02f, 0 },

	{ "man_scar_props206", CVector(-0.53f, -0.42f, -1.03f), CVector(0.48f, 0.53f, 1.03f), 0.0f, 0.95f, 1.00f, 2.06f, THING_CLEAR },
	{ "bank_palms28", CVector(-9.0f, -9.0f, -9.0f), CVector(9.0f, 9.0f, 9.0f), 0.0f, 1.10f, 1.10f, 1.80f, THING_CLEAR },
	{ "bank_palms28", CVector(-9.0f, -9.0f, -9.0f), CVector(9.0f, 9.0f, 9.0f), 0.0f, 1.10f, 1.10f, 1.80f, THING_CLEAR },

	{ "scarinterior1", CVector(-1.42f, 1.35f, 0.90f), CVector(-0.42f, 2.36f, 1.46f), 0.0f, 1.0f, 1.0f, 0.56f, THING_GLOWS },
	{ "htl_fan_rotate_dy", CVector(-1.21f, -1.21f, -0.08f), CVector(1.21f, 1.21f, 0.41f), 0.0f, 2.42f, 2.42f, 0.49f, 0 },
	{ "man_f_chandelier", CVector(-1.39f, -1.39f, -1.13f), CVector(1.39f, 1.39f, 1.13f), 0.0f, 2.78f, 2.78f, 2.26f, THING_GLOWS | THING_CLEAR },
	{ "scarinterior1", CVector(-1.69f, 4.13f, 0.56f), CVector(-1.21f, 4.40f, 0.90f), 270.0f, 0.48f, 0.27f, 0.34f, THING_GLOWS },
	{ "scarinterior1", CVector(-2.50f, -0.73f, -0.87f), CVector(-2.02f, -0.70f, 0.80f), 90.0f, 0.48f, 0.03f, 1.67f, 0 },

	{ "lw_roombitsc", CVector(-2.58f, -3.54f, 1.36f), CVector(-1.25f, -3.50f, 2.30f), 90.0f, 1.33f, 0.04f, 0.94f, 0 },
	{ "lw_roombitsc", CVector(0.67f, -3.54f, 1.36f), CVector(2.01f, -3.50f, 2.30f), 90.0f, 1.34f, 0.04f, 0.94f, 0 },
	{ "lw_roombitsc", CVector(-1.19f, 3.71f, 1.21f), CVector(0.66f, 3.76f, 2.40f), 270.0f, 1.85f, 0.05f, 1.19f, 0 },
	{ "lw_roombitsc", CVector(2.23f, 2.78f, 1.22f), CVector(2.25f, 3.63f, 1.76f), 180.0f, 0.85f, 0.02f, 0.54f, 0 },

	{ "scarinterior1", CVector(1.33f, -2.10f, -0.87f), CVector(1.83f, -1.59f, -0.51f), 0.0f, 0.51f, 0.50f, 0.36f, 0 },
	{ "man_sdr_rug", CVector(-2.45f, -1.58f, -0.10f), CVector(2.45f, 1.58f, 0.10f), 90.0f, 4.90f, 3.16f, 0.02f, THING_CLEAR },
	{ "cardboardbox", CVector(-9.0f, -9.0f, -9.0f), CVector(9.0f, 9.0f, 9.0f), 0.0f, 0.60f, 0.80f, 0.80f, 0 },
	{ "cardboardbox4", CVector(-9.0f, -9.0f, -9.0f), CVector(9.0f, 9.0f, 9.0f), 0.0f, 1.00f, 1.00f, 0.90f, 0 },
	{ "blackbag1", CVector(-9.0f, -9.0f, -9.0f), CVector(9.0f, 9.0f, 9.0f), 0.0f, 0.90f, 0.90f, 0.90f, 0 },
	{ "gunbox", CVector(-9.0f, -9.0f, -9.0f), CVector(9.0f, 9.0f, 9.0f), 0.0f, 0.80f, 0.70f, 0.70f, 0 },
	{ "junk_tyre", CVector(-9.0f, -9.0f, -9.0f), CVector(9.0f, 9.0f, 9.0f), 0.0f, 0.60f, 0.60f, 0.20f, 0 },
	{ "pizzabox", CVector(-9.0f, -9.0f, -9.0f), CVector(9.0f, 9.0f, 9.0f), 0.0f, 0.70f, 0.70f, 0.10f, 0 },
	{ "hot_mags1", CVector(-0.71f, 2.34f, -0.02f), CVector(-0.24f, 2.82f, 0.02f), 0.0f, 0.48f, 0.47f, 0.03f, 0 },
	{ "wastebin", CVector(-9.0f, -9.0f, -9.0f), CVector(9.0f, 9.0f, 9.0f), 0.0f, 0.60f, 0.60f, 0.80f, THING_CLEAR },
	{ "gardenbencha", CVector(-9.0f, -9.0f, -9.0f), CVector(9.0f, 9.0f, 9.0f), 90.0f, 2.30f, 0.53f, 0.61f, 0 },

	{ "mall_hardware", CVector(-4.93f, 0.59f, -2.39f), CVector(-3.95f, 3.16f, 0.12f), 0.0f, 2.57f, 0.98f, 2.51f, 0 },
	{ "mall_hardware", CVector(-4.93f, 3.31f, -2.39f), CVector(-3.95f, 5.88f, 0.12f), 0.0f, 2.57f, 0.98f, 2.51f, 0 },
	{ "mall_hardware", CVector(-4.9f, -4.83f, -2.39f), CVector(-4.45f, -2.57f, -1.08f), 0.0f, 2.26f, 0.45f, 1.31f, 0 },
	{ "mall_hardware", CVector(0.79f, -9.24f, -1.96f), CVector(2.14f, -9.22f, -0.02f), 90.0f, 1.35f, 0.03f, 1.94f, 0 },
	{ "wash_hardwares", CVector(0.32f, 1.17f, -3.8f), CVector(2.79f, 1.73f, -0.33f), 270.0f, 2.47f, 0.56f, 3.47f, 0 },
	{ "ml_gap", CVector(6.28f, -6.43f, 1.47f), CVector(6.94f, -5.93f, 3.41f), 0.0f, 0.50f, 0.66f, 1.94f, THING_BOTH },
	{ "ml_gap", CVector(0.05f, 7.05f, -4.72f), CVector(0.55f, 7.72f, -2.92f), 90.0f, 0.50f, 0.67f, 1.80f, THING_BOTH },
	{ "ml_gap", CVector(9.4f, -9.82f, 0.73f), CVector(10.6f, -8.62f, 1.7f), 0.0f, 1.20f, 1.20f, 0.97f, 0 },
	{ "ml_gap", CVector(9.52f, 1.83f, 0.73f), CVector(10.28f, 2.59f, 2.25f), 0.0f, 0.76f, 0.76f, 1.52f, THING_CLEAR },
	{ "dtns_kbshop1", CVector(1.66f, -10.38f, -1.06f), CVector(2.24f, -9.8f, -0.65f), 0.0f, 0.58f, 0.58f, 0.41f, 0 },
	{ "ml_tarbrush", CVector(0.03f, 5.85f, -2.57f), CVector(1.96f, 6.65f, -1.72f), 270.0f, 1.93f, 0.80f, 0.85f, 0 },
	{ "cop_mainroom", CVector(-18.63f, 5.13f, -2.07f), CVector(-15.12f, 6.37f, -1.18f), 90.0f, 3.51f, 1.24f, 0.80f, 0 },
	{ "bank_officedesks1", CVector(-3.13f, 1.3f, -0.46f), CVector(-1.68f, 4.21f, 0.46f), 0.0f, 2.91f, 1.45f, 0.92f, THING_BOTH },
	{ "cop_mainroom", CVector(-18.65f, -5.0f, -2.07f), CVector(-17.97f, -4.17f, -0.17f), 90.0f, 0.68f, 0.83f, 1.90f, 0 },
	{ "cop_mainroom", CVector(-3.48f, 5.64f, 1.3f), CVector(-2.04f, 5.96f, 1.96f), 270.0f, 1.44f, 0.32f, 0.66f, 0 },
	{ "cop_mainroom", CVector(-9.42f, 8.45f, -1.33f), CVector(-8.89f, 9.03f, -1.18f), 270.0f, 0.53f, 0.58f, 0.15f, 0 },
	{ "cop_mainroom", CVector(-10.77f, 8.95f, -1.34f), CVector(-10.33f, 9.32f, -1.19f), 270.0f, 0.44f, 0.37f, 0.15f, 0 },
	{ "cop_processing", CVector(4.18f, 1.72f, -1.02f), CVector(5.1f, 2.06f, -0.39f), 270.0f, 0.92f, 0.34f, 0.63f, 0 },
	{ "cop_mainroom", CVector(-17.17f, -1.58f, 1.87f), CVector(-15.21f, -1.01f, 2.14f), 90.0f, 1.96f, 0.57f, 0.27f, THING_GLOWS },
	{ "pw_press1_03", CVector(-4.48f, -2.75f, -0.77f), CVector(-1.73f, -0.66f, 0.77f), 270.0f, 2.75f, 2.09f, 1.54f, 0 },
	{ "vendmach", CVector(-9.0f, -9.0f, -9.0f), CVector(9.0f, 9.0f, 9.0f), 270.0f, 1.12f, 0.58f, 2.20f, 0 },
	{ "cof_shpdetail1", CVector(2.57f, -5.41f, -1.22f), CVector(3.67f, -2.88f, 0.03f), 0.0f, 2.53f, 1.10f, 1.10f, THING_BOTH },
	{ "cof_shpdetail1", CVector(1.47f, 6.24f, -1.21f), CVector(1.93f, 6.69f, -0.3f), 0.0f, 0.46f, 0.45f, 0.91f, 0 },
	{ "cof_shpdetail1", CVector(-0.29f, -0.3f, -1.09f), CVector(0.29f, 0.3f, 1.09f), 0.0f, 0.58f, 0.60f, 2.18f, THING_BOTH },
	{ "deli_interior", CVector(-6.18f, -5.09f, -0.1f), CVector(-3.26f, -3.94f, 1.9f), 90.0f, 2.92f, 1.15f, 2.00f, 0 },
	{ "deli_interior", CVector(0.03f, -5.09f, -0.1f), CVector(1.53f, -4.4f, 1.9f), 90.0f, 1.50f, 0.69f, 2.00f, 0 },
	{ "ml_cofcounter1", CVector(-0.97f, -0.34f, 0.3f), CVector(-0.11f, 1.39f, 1.36f), 0.0f, 1.73f, 0.86f, 1.06f, THING_BOTH },
	{ "recordingstudio", CVector(1.95f, 0.87f, 2.79f), CVector(1.98f, 1.49f, 3.59f), 180.0f, 0.62f, 0.03f, 0.80f, 0 },
	{ "cof_bardetail", CVector(-2.92f, -3.18f, 0.7f), CVector(-2.72f, -2.47f, 1.4f), 180.0f, 0.71f, 0.20f, 0.70f, 0 },
	{ "mlrecords", CVector(-9.0f, -9.0f, -9.0f), CVector(9.0f, 9.0f, 9.0f), 0.0f, 3.82f, 1.50f, 1.20f, THING_BOTH },
	{ "ml_record3", CVector(1.46f, -3.96f, -1.34f), CVector(1.81f, -3.62f, 0.28f), 0.0f, 0.35f, 0.34f, 1.62f, 0 },
	{ "ml_borders", CVector(0.77f, -4.43f, -1.3f), CVector(1.26f, -3.95f, 0.33f), 0.0f, 0.49f, 0.48f, 1.63f, 0 },
	{ "ml_borders", CVector(0.42f, 3.74f, -1.34f), CVector(1.24f, 6.35f, 0.06f), 180.0f, 2.61f, 0.82f, 1.40f, THING_BOTH },
	{ "jewler_shop", CVector(-1.67f, -3.68f, -1.99f), CVector(-0.48f, -2.49f, -0.6f), 0.0f, 1.19f, 1.19f, 1.39f, THING_CLEAR },
	{ "woodenbox", CVector(-9.0f, -9.0f, -9.0f), CVector(9.0f, 9.0f, 9.0f), 0.0f, 1.37f, 1.34f, 1.22f, 0 },
	{ "palette", CVector(-9.0f, -9.0f, -9.0f), CVector(9.0f, 9.0f, 9.0f), 90.0f, 2.72f, 2.50f, 0.52f, 0 },
	{ "barrel1", CVector(-9.0f, -9.0f, -9.0f), CVector(9.0f, 9.0f, 9.0f), 0.0f, 0.76f, 0.88f, 1.13f, 0 },
	{ "barrel4", CVector(-9.0f, -9.0f, -9.0f), CVector(9.0f, 9.0f, 9.0f), 0.0f, 0.76f, 0.88f, 1.13f, 0 },
	{ "cardboardbox2", CVector(-9.0f, -9.0f, -9.0f), CVector(9.0f, 9.0f, 9.0f), 0.0f, 0.76f, 0.72f, 0.68f, 0 },
	{ "mb_ammobox1", CVector(-16.1f, 20.54f, -0.39f), CVector(-14.72f, 21.46f, 0.39f), 270.0f, 1.38f, 0.92f, 0.78f, 0 },
	{ "trafficcone", CVector(-9.0f, -9.0f, -9.0f), CVector(9.0f, 9.0f, 9.0f), 0.0f, 0.58f, 0.56f, 0.83f, 0 },
	{ "htl_fan_static_dy", CVector(-9.0f, -9.0f, -9.0f), CVector(9.0f, 9.0f, 9.0f), 0.0f, 0.52f, 0.52f, 0.77f, 0 },
};

// ------------------------------------------------------------- floor plans

enum { K_HALL, K_LIVING, K_KITCHEN, K_BED, K_BATH, K_DINING, K_STUDY, K_STORE,
	K_LIVING_KITCHEN,         // both in one
	K_STUDIO,                 // bed and sofa in one
	// where people work, see SmartWork.inl
	K_OFFICE, K_RECEPTION, K_PRIVATE, K_BOSS, K_MEETING, K_ARCHIVE, K_STAFF, K_TOILETS,
	K_DEPOT, K_WORKS, K_STOCK, K_SHOP, K_TABLES, K_GALLEY };

#define PLAN_ROOMS 11
#define PLAN_GAPS 24

struct PlanRoom {
	float x0, y0, x1, y1;
	int kind;
};

struct PlanGap {
	int kind;                 // GAP_WINDOW and GAP_FRONT: width only, the height comes from the style
	float x, y;
	bool alongX;
	float width;
};

struct FloorPlan {
	PlanRoom rooms[PLAN_ROOMS];
	PlanGap gaps[PLAN_GAPS];
	float inX, inY;
};

enum { L_SHACK, L_ROW, L_NOOK, L_CABIN, L_HAVANA, L_MOTEL, L_CORRIDOR, L_ANGLE, L_SUITE, L_TEE, L_LOFT, L_FAMILY,
	L_BUNGALOW, L_MANSION, L_WINGS, L_PENTHOUSE,
	L_BEDSIT, L_SHOTGUN, L_SIDEHALL, L_TWOBED, L_CORNER, L_LODGER, L_PORCHROOM, L_LONGROOM,
	L_BACKYARD, L_SPLIT, L_CROSS, L_RAILROAD, L_GALLERY, L_PATIO, L_STUDIO, L_TWOWAY, L_ZIGZAG,
	L_BOWTIE, L_ARTIST, L_COURT, L_TERRACE, L_PANORAMA, L_SPLITBED, L_LIBRARY, L_SUNROOM, L_DUPLEX,
	L_ATRIUM, L_GARDEN, L_ESTATE, L_VERANDA, L_CLUBHOUSE, L_HOUSE, L_TRIPLE, L_OPENPLAN,
	L_OFFICE_FLOOR, L_OFFICE_LONG, L_OFFICE_SMALL, L_OFFICE_TRADING, L_OFFICE_PARTNERS,
	L_OFFICE_CORNER, L_DEPOT_HALL, L_DEPOT_WIDE, L_DEPOT_TWIN, L_FACTORY, L_WORKSHOP, L_SHOP_WIDE,
	L_SHOP_DEEP, L_SHOP_DOUBLE, L_SHOP_SMALL, L_CAFE_CORNER, L_CAFE_WIDE, L_TWIN, L_SNUG, L_PIER,
	L_HOOK, L_STEPS, L_TANDEM, L_QUAD, L_ELL, L_ENFILADE, L_BAYFRONT, L_CLOISTER, L_SPIRAL,
	L_GREATROOM, L_MIRADOR, L_LAGOON, L_SALON, L_POOLSIDE, L_BELVEDERE, L_OFFICE_TWIN,
	L_OFFICE_STUDIO, L_OFFICE_PASSAGE, L_OFFICE_DECK, L_OFFICE_SUITE, L_OFFICE_BUREAU, L_DEPOT_LONG,
	L_DEPOT_SMALL, L_DEPOT_ELL, L_WORKSHOP_TWO, L_FACTORY_LONG, L_FACTORY_YARD, L_ANNEX, L_LOFTLET,
	L_FOURSQUARE, L_CRANK, L_WINDMILL, L_RIVIERA, L_OFFICE_NARROW, L_OFFICE_PAIR, L_DEPOT_THREE,
	L_WORKSHOP_DEEP, L_SHOP_CORNER, L_SHOP_LONG, L_SHOP_ELL, L_SHOP_TWIN, L_SHOP_BACKROOM,
	L_SHOP_KIOSK, L_SHOP_ARCADE, L_CAFE_DEEP, L_CAFE_TWO, L_CAFE_SMALL, L_CAFE_BACK,
	NUM_PLANS };

#define NO_ROOM { 0.0f, 0.0f, 0.0f, 0.0f, 0 }

static const FloorPlan floorPlans[NUM_PLANS] = {
	// L_SHACK: one room to live and cook in, a bedroom and a washroom behind
	{ {
		{ -2.6f, 0.0f, 2.6f, 4.8f, K_LIVING_KITCHEN },
		{ -2.6f, 4.8f, 0.5f, 8.4f, K_BED },
		{  0.5f, 4.8f, 2.6f, 7.4f, K_BATH },
	}, {
		{ GAP_FRONT, 1.2f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, -0.4f, 4.8f, true, 1.1f }, { GAP_DOORWAY, 1.6f, 4.8f, true, 1.1f },
		{ GAP_WINDOW, -2.6f, 1.7f, false, 1.3f }, { GAP_WINDOW, -1.4f, 8.4f, true, 1.2f },
	}, 1.2f, 1.6f },
	// L_ROW: one room behind the other
	{ {
		{ 0.0f, 0.0f, 4.0f, 4.6f, K_LIVING },
		{ 0.0f, 4.6f, 4.0f, 7.8f, K_KITCHEN },
		{ 0.0f, 7.8f, 4.0f, 11.8f, K_BED },
		{ 4.0f, 5.0f, 6.2f, 7.6f, K_BATH },
	}, {
		{ GAP_FRONT, 0.9f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 3.0f, 4.6f, true, 1.1f }, { GAP_DOORWAY, 3.0f, 7.8f, true, 1.1f }, { GAP_DOORWAY, 4.0f, 6.3f, false, 1.1f },
		{ GAP_WINDOW, 2.6f, 0.0f, true, 1.4f }, { GAP_WINDOW, 0.0f, 2.4f, false, 1.4f }, { GAP_WINDOW, 1.6f, 11.8f, true, 1.4f },
	}, 0.9f, 1.6f },
	// L_NOOK: a room with an alcove for the bed
	{ {
		{ 0.0f, 0.0f, 5.4f, 4.4f, K_LIVING_KITCHEN },
		{ 0.0f, 4.4f, 3.0f, 7.8f, K_BED },
		{ 3.0f, 4.4f, 5.4f, 7.0f, K_BATH },
	}, {
		{ GAP_FRONT, 4.4f, 0.0f, true, 1.0f },
		{ GAP_OPEN, 1.7f, 4.4f, true, 2.2f }, { GAP_DOORWAY, 4.4f, 4.4f, true, 1.1f },
		{ GAP_WINDOW, 1.8f, 0.0f, true, 1.5f }, { GAP_WINDOW, 0.0f, 6.0f, false, 1.2f },
	}, 4.4f, 1.6f },
	// L_CABIN: a hut on stilts
	{ {
		{ -3.8f, 0.0f, 3.8f, 5.4f, K_LIVING_KITCHEN },
		{ -3.8f, 5.4f, 0.4f, 9.0f, K_BED },
		{  0.4f, 5.4f, 3.8f, 9.0f, K_STORE },
	}, {
		{ GAP_FRONT, 0.0f, 0.0f, true, 1.1f },
		{ GAP_DOORWAY, -0.6f, 5.4f, true, 1.2f }, { GAP_DOORWAY, 1.6f, 5.4f, true, 1.2f },
		{ GAP_WINDOW, -2.2f, 0.0f, true, 1.6f }, { GAP_WINDOW, 2.2f, 0.0f, true, 1.6f }, { GAP_WINDOW, -3.8f, 7.2f, false, 1.2f },
		{ GAP_WINDOW, 3.8f, 2.6f, false, 1.4f },
	}, 0.0f, 1.7f },
	// L_HAVANA: living room in front, kitchen beside it, a passage to the bedrooms
	{ {
		{ 0.0f, 0.0f, 5.2f, 4.8f, K_LIVING },
		{ 5.2f, 0.0f, 8.6f, 4.8f, K_KITCHEN },
		{ 3.6f, 4.8f, 5.2f, 9.2f, K_HALL },
		{ -0.4f, 4.8f, 3.6f, 9.0f, K_BED },
		{ 5.2f, 4.8f, 7.8f, 7.2f, K_BATH },
		{ 3.0f, 9.2f, 7.4f, 13.0f, K_BED },
	}, {
		{ GAP_FRONT, 1.2f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 5.2f, 2.0f, false, 1.4f }, { GAP_DOORWAY, 4.4f, 4.8f, true, 1.1f }, { GAP_DOORWAY, 3.6f, 8.0f, false, 1.1f },
		{ GAP_DOORWAY, 5.2f, 6.0f, false, 1.1f }, { GAP_DOORWAY, 4.4f, 9.2f, true, 1.1f },
		{ GAP_WINDOW, 3.2f, 0.0f, true, 1.6f }, { GAP_WINDOW, 6.9f, 0.0f, true, 1.3f }, { GAP_WINDOW, -0.4f, 7.0f, false, 1.4f },
		{ GAP_WINDOW, 5.2f, 13.0f, true, 1.5f },
	}, 1.2f, 1.7f },
	// L_MOTEL: a big room, bath and kitchenette behind it
	{ {
		{ 0.0f, 0.0f, 5.2f, 6.8f, K_STUDIO },
		{ 0.0f, 6.8f, 2.5f, 9.4f, K_BATH },
		{ 2.5f, 6.8f, 5.2f, 9.4f, K_KITCHEN },
	}, {
		{ GAP_FRONT, 1.0f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 1.3f, 6.8f, true, 1.1f }, { GAP_OPEN, 4.0f, 6.8f, true, 1.6f },
		{ GAP_WINDOW, 3.4f, 0.0f, true, 2.0f }, { GAP_WINDOW, 3.9f, 9.4f, true, 1.0f },
	}, 1.0f, 1.7f },
	// L_CORRIDOR: rooms to both sides of a long passage
	{ {
		{ 0.0f, 0.0f, 1.8f, 11.4f, K_HALL },
		{ 1.8f, 0.0f, 6.8f, 5.0f, K_LIVING },
		{ 1.8f, 5.0f, 5.4f, 8.4f, K_KITCHEN },
		{ 1.8f, 8.4f, 6.2f, 12.6f, K_BED },
		{ -2.8f, 1.2f, 0.0f, 3.9f, K_BATH },
		{ -4.0f, 3.9f, 0.0f, 8.0f, K_BED },
	}, {
		{ GAP_FRONT, 0.9f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 1.8f, 2.6f, false, 1.4f }, { GAP_DOORWAY, 1.8f, 6.4f, false, 1.1f }, { GAP_DOORWAY, 1.8f, 9.8f, false, 1.1f },
		{ GAP_DOORWAY, 0.0f, 2.5f, false, 1.1f }, { GAP_DOORWAY, 0.0f, 5.4f, false, 1.1f },
		{ GAP_WINDOW, 6.8f, 2.5f, false, 1.8f }, { GAP_WINDOW, 5.4f, 6.9f, false, 1.2f }, { GAP_WINDOW, 4.0f, 12.6f, true, 1.5f },
		{ GAP_WINDOW, -4.0f, 6.0f, false, 1.4f },
	}, 0.9f, 1.7f },
	// L_ANGLE: an L round the hall
	{ {
		{ 0.0f, 0.0f, 2.4f, 6.4f, K_HALL },
		{ 2.4f, 0.0f, 9.0f, 5.4f, K_LIVING },
		{ 2.4f, 5.4f, 7.2f, 9.2f, K_KITCHEN },
		{ -5.0f, 2.4f, 0.0f, 7.4f, K_BED },
		{ -3.4f, -0.8f, 0.0f, 2.4f, K_BATH },
	}, {
		{ GAP_FRONT, 1.2f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 2.4f, 2.0f, false, 1.5f }, { GAP_DOORWAY, 4.4f, 5.4f, true, 1.9f }, { GAP_DOORWAY, 0.0f, 4.6f, false, 1.2f },
		{ GAP_DOORWAY, 0.0f, 1.4f, false, 1.2f },
		{ GAP_WINDOW, 9.0f, 2.7f, false, 1.8f }, { GAP_WINDOW, 5.6f, 9.2f, true, 1.4f }, { GAP_WINDOW, -2.4f, 7.4f, true, 1.5f },
	}, 1.2f, 1.7f },
	// L_SUITE: a hotel suite, the bedroom open to the living room
	{ {
		{ 0.0f, 0.0f, 7.0f, 5.4f, K_LIVING },
		{ 0.0f, 5.4f, 6.0f, 10.4f, K_BED },
		{ 6.0f, 6.4f, 9.2f, 9.8f, K_BATH },
		{ 7.0f, 0.4f, 10.2f, 4.4f, K_KITCHEN },
	}, {
		{ GAP_FRONT, 1.2f, 0.0f, true, 1.1f },
		{ GAP_OPEN, 3.2f, 5.4f, true, 3.0f }, { GAP_DOORWAY, 6.0f, 7.4f, false, 1.1f }, { GAP_DOORWAY, 7.0f, 2.6f, false, 1.3f },
		{ GAP_WINDOW, 4.4f, 0.0f, true, 2.2f }, { GAP_WINDOW, 0.0f, 7.6f, false, 2.0f }, { GAP_WINDOW, 8.6f, 0.4f, true, 1.2f },
	}, 1.2f, 1.7f },
	// L_TEE: a short hall into a wide room
	{ {
		{ -1.3f, 0.0f, 1.3f, 3.6f, K_HALL },
		{ -5.6f, 3.6f, 5.6f, 8.8f, K_LIVING },
		{ -5.6f, -0.8f, -1.3f, 3.6f, K_BED },
		{  1.3f, -0.4f, 5.2f, 3.6f, K_KITCHEN },
		{  5.6f, 4.2f, 8.4f, 7.4f, K_BATH },
	}, {
		{ GAP_FRONT, 0.0f, 0.0f, true, 1.1f },
		{ GAP_OPEN, 0.0f, 3.6f, true, 1.7f }, { GAP_DOORWAY, -3.6f, 3.6f, true, 1.2f }, { GAP_DOORWAY, 3.0f, 3.6f, true, 1.4f },
		{ GAP_DOORWAY, 5.6f, 5.2f, false, 1.1f },
		{ GAP_WINDOW, -2.6f, 8.8f, true, 2.4f }, { GAP_WINDOW, 2.6f, 8.8f, true, 2.4f }, { GAP_WINDOW, -5.6f, 1.2f, false, 1.5f },
		{ GAP_WINDOW, 3.2f, -0.4f, true, 1.2f },
	}, 0.0f, 1.7f },
	// L_LOFT: one long room, the rest behind it
	{ {
		{ 0.0f, 0.0f, 7.2f, 6.6f, K_LIVING },
		{ 7.2f, 0.0f, 11.4f, 6.6f, K_DINING },
		{ 11.4f, 1.0f, 14.8f, 5.6f, K_KITCHEN },
		{ 0.0f, 6.6f, 5.2f, 11.2f, K_BED },
		{ 5.2f, 6.6f, 8.2f, 9.8f, K_BATH },
		{ 8.2f, 6.6f, 11.8f, 10.4f, K_STUDY },
	}, {
		{ GAP_FRONT, 6.0f, 0.0f, true, 1.2f },
		{ GAP_OPEN, 7.2f, 3.3f, false, 4.6f }, { GAP_OPEN, 11.4f, 3.4f, false, 2.2f }, { GAP_DOORWAY, 4.0f, 6.6f, true, 1.2f },
		{ GAP_DOORWAY, 5.2f, 8.2f, false, 1.1f }, { GAP_DOORWAY, 9.6f, 6.6f, true, 1.2f },
		{ GAP_WINDOW, 0.0f, 3.3f, false, 2.8f }, { GAP_WINDOW, 2.6f, 0.0f, true, 2.4f }, { GAP_WINDOW, 9.4f, 0.0f, true, 2.4f },
		{ GAP_WINDOW, 0.0f, 9.0f, false, 1.8f }, { GAP_WINDOW, 10.0f, 10.4f, true, 1.6f },
	}, 6.0f, 1.8f },
	// L_FAMILY: two bedrooms
	{ {
		{ 0.0f, 0.0f, 2.2f, 7.8f, K_HALL },
		{ 2.2f, 0.0f, 8.0f, 5.2f, K_LIVING },
		{ 2.2f, 5.2f, 6.2f, 9.2f, K_KITCHEN },
		{ -3.0f, -0.2f, 0.0f, 2.8f, K_BATH },
		{ -4.8f, 2.8f, 0.0f, 7.2f, K_BED },
		{ -2.4f, 7.8f, 2.2f, 11.8f, K_BED },
	}, {
		{ GAP_FRONT, 1.1f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 2.2f, 2.0f, false, 1.5f }, { GAP_DOORWAY, 2.2f, 6.6f, false, 1.2f }, { GAP_DOORWAY, 0.0f, 1.3f, false, 1.1f },
		{ GAP_DOORWAY, 0.0f, 4.2f, false, 1.1f }, { GAP_DOORWAY, 1.1f, 7.8f, true, 1.1f },
		{ GAP_WINDOW, 5.2f, 0.0f, true, 2.0f }, { GAP_WINDOW, 8.0f, 2.8f, false, 1.6f }, { GAP_WINDOW, 4.2f, 9.2f, true, 1.4f },
		{ GAP_WINDOW, -4.8f, 5.0f, false, 1.5f }, { GAP_WINDOW, -0.6f, 11.8f, true, 1.5f },
	}, 1.1f, 1.7f },
	// L_BUNGALOW: a villa on one floor
	{ {
		{ -1.7f, 0.0f, 1.7f, 5.4f, K_HALL },
		{ 1.7f, -1.4f, 9.4f, 5.4f, K_LIVING },
		{ 1.7f, 5.4f, 6.6f, 10.0f, K_DINING },
		{ 6.6f, 5.4f, 10.8f, 10.0f, K_KITCHEN },
		{ -7.2f, -0.6f, -1.7f, 4.6f, K_BED },
		{ -7.2f, 4.6f, -3.8f, 8.2f, K_BATH },
		{ -3.8f, 5.4f, 1.7f, 7.0f, K_HALL },
		{ -3.8f, 7.0f, 1.7f, 11.4f, K_BED },
	}, {
		{ GAP_FRONT, 0.0f, 0.0f, true, 1.2f },
		{ GAP_OPEN, 1.7f, 2.4f, false, 2.4f }, { GAP_OPEN, 4.2f, 5.4f, true, 2.4f }, { GAP_DOORWAY, 6.6f, 7.4f, false, 1.4f },
		{ GAP_DOORWAY, -1.7f, 2.2f, false, 1.2f }, { GAP_OPEN, 0.0f, 5.4f, true, 1.6f }, { GAP_DOORWAY, -3.8f, 6.2f, false, 1.1f },
		{ GAP_DOORWAY, -1.0f, 7.0f, true, 1.2f },
		{ GAP_WINDOW, 5.6f, -1.4f, true, 3.0f }, { GAP_WINDOW, 9.4f, 2.0f, false, 2.4f }, { GAP_WINDOW, 4.2f, 10.0f, true, 2.2f },
		{ GAP_WINDOW, 8.8f, 10.0f, true, 1.4f }, { GAP_WINDOW, -4.4f, -0.6f, true, 2.2f }, { GAP_WINDOW, -1.0f, 11.4f, true, 2.0f },
	}, 0.0f, 1.8f },
	// L_MANSION: a great hall with everything round it
	{ {
		{ -3.8f, 0.0f, 3.8f, 8.0f, K_HALL },
		{ 3.8f, -0.6f, 13.0f, 8.0f, K_LIVING },
		{ -3.8f, 8.0f, 3.8f, 11.0f, K_HALL },
		{ 3.8f, 8.0f, 10.8f, 13.4f, K_DINING },
		{ 10.8f, 8.0f, 15.6f, 13.4f, K_KITCHEN },
		{ -10.8f, 0.0f, -3.8f, 6.0f, K_STUDY },
		{ -11.4f, 6.0f, -3.8f, 12.0f, K_BED },
		{ -9.0f, 12.0f, -4.4f, 16.0f, K_BATH },
		{ -3.4f, 11.0f, 3.2f, 16.0f, K_BED },
	}, {
		{ GAP_FRONT, 0.0f, 0.0f, true, 1.6f },
		{ GAP_OPEN, 3.8f, 3.6f, false, 3.0f }, { GAP_OPEN, 0.0f, 8.0f, true, 3.4f }, { GAP_DOORWAY, 3.8f, 9.6f, false, 1.4f },
		{ GAP_DOORWAY, 10.8f, 10.6f, false, 1.4f }, { GAP_DOORWAY, -3.8f, 3.4f, false, 1.6f }, { GAP_DOORWAY, -3.8f, 9.6f, false, 1.4f },
		{ GAP_DOORWAY, -6.4f, 12.0f, true, 1.2f }, { GAP_DOORWAY, 0.0f, 11.0f, true, 1.4f }, { GAP_OPEN, 7.0f, 8.0f, true, 2.4f },
		{ GAP_WINDOW, 8.4f, -0.6f, true, 3.6f }, { GAP_WINDOW, 13.0f, 3.8f, false, 3.0f }, { GAP_WINDOW, 7.2f, 13.4f, true, 2.6f },
		{ GAP_WINDOW, 13.2f, 13.4f, true, 1.6f }, { GAP_WINDOW, -7.4f, 0.0f, true, 2.6f }, { GAP_WINDOW, -11.4f, 9.0f, false, 2.6f },
		{ GAP_WINDOW, 0.0f, 16.0f, true, 2.2f },
	}, 0.0f, 2.0f },
	// L_WINGS: a wide house, two wings and a great room at the back
	{ {
		{ -2.8f, 0.0f, 2.8f, 6.2f, K_HALL },
		{ -6.4f, 6.2f, 6.4f, 13.6f, K_LIVING },
		{ -9.0f, 0.0f, -2.8f, 6.2f, K_STUDY },
		{ -13.0f, 6.2f, -6.4f, 12.4f, K_BED },
		{ -13.0f, 2.0f, -9.0f, 6.2f, K_BATH },
		{ 2.8f, 0.0f, 9.0f, 6.2f, K_DINING },
		{ 9.0f, 0.6f, 13.8f, 6.2f, K_KITCHEN },
		{ 6.4f, 6.2f, 12.6f, 12.0f, K_BED },
	}, {
		{ GAP_FRONT, 0.0f, 0.0f, true, 1.6f },
		{ GAP_OPEN, 0.0f, 6.2f, true, 3.2f }, { GAP_DOORWAY, -2.8f, 3.0f, false, 1.5f }, { GAP_OPEN, 2.8f, 3.0f, false, 2.2f },
		{ GAP_DOORWAY, 9.0f, 3.2f, false, 1.4f }, { GAP_DOORWAY, -6.4f, 8.6f, false, 1.4f }, { GAP_DOORWAY, -10.8f, 6.2f, true, 1.2f },
		{ GAP_DOORWAY, 6.4f, 8.6f, false, 1.4f },
		{ GAP_WINDOW, -3.0f, 13.6f, true, 3.4f }, { GAP_WINDOW, 3.0f, 13.6f, true, 3.4f }, { GAP_WINDOW, -5.8f, 0.0f, true, 2.4f },
		{ GAP_WINDOW, 6.0f, 0.0f, true, 2.4f }, { GAP_WINDOW, -13.0f, 9.4f, false, 2.4f }, { GAP_WINDOW, 12.6f, 9.4f, false, 2.4f },
		{ GAP_WINDOW, 11.4f, 0.6f, true, 1.6f },
	}, 0.0f, 2.0f },
	// L_PENTHOUSE: glass to three sides
	{ {
		{ 0.0f, 0.0f, 8.4f, 7.2f, K_LIVING },
		{ 8.4f, 0.0f, 12.6f, 7.2f, K_DINING },
		{ 12.6f, 0.4f, 18.4f, 6.4f, K_BED },
		{ 13.4f, 6.4f, 17.0f, 10.0f, K_BATH },
		{ 0.0f, 7.2f, 4.6f, 11.6f, K_KITCHEN },
		{ 4.6f, 7.2f, 10.0f, 11.6f, K_STUDY },
	}, {
		{ GAP_FRONT, 7.4f, 0.0f, true, 1.4f },
		{ GAP_OPEN, 8.4f, 4.4f, false, 4.4f }, { GAP_DOORWAY, 12.6f, 3.2f, false, 1.4f }, { GAP_DOORWAY, 15.4f, 6.4f, true, 1.2f },
		{ GAP_OPEN, 2.6f, 7.2f, true, 2.0f }, { GAP_DOORWAY, 6.4f, 7.2f, true, 1.4f },
		{ GAP_WINDOW, 0.0f, 3.4f, false, 4.6f }, { GAP_WINDOW, 3.4f, 0.0f, true, 4.4f }, { GAP_WINDOW, 10.6f, 0.0f, true, 2.6f },
		{ GAP_WINDOW, 18.4f, 3.4f, false, 3.6f }, { GAP_WINDOW, 7.4f, 11.6f, true, 2.6f }, { GAP_WINDOW, 1.6f, 11.6f, true, 1.4f },
	}, 7.4f, 1.9f },
	// L_BEDSIT: one room for everything
	{ {
		{ 0.0f, 0.0f, 5.0f, 5.4f, K_STUDIO },
		{ 5.0f, 1.0f, 7.4f, 3.8f, K_BATH },
	}, {
		{ GAP_FRONT, 1.2f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 5.0f, 2.4f, false, 1.1f },
		{ GAP_WINDOW, 3.5f, 0.0f, true, 1.5f },
		{ GAP_WINDOW, 2.5f, 5.4f, true, 1.6f },
	}, 1.2f, 1.7f },
	// L_SHOTGUN: narrow, the bath halfway
	{ {
		{ 0.0f, 0.0f, 3.8f, 5.0f, K_LIVING_KITCHEN },
		{ 0.0f, 5.0f, 2.4f, 7.8f, K_BATH },
		{ 2.4f, 5.0f, 3.8f, 7.8f, K_HALL },
		{ 0.0f, 7.8f, 3.8f, 11.6f, K_BED },
	}, {
		{ GAP_FRONT, 1.0f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 3.1f, 5.0f, true, 1.1f },
		{ GAP_DOORWAY, 2.4f, 6.4f, false, 1.1f },
		{ GAP_DOORWAY, 3.1f, 7.8f, true, 1.1f },
		{ GAP_WINDOW, 0.0f, 2.5f, false, 1.4f },
		{ GAP_WINDOW, 1.9f, 11.6f, true, 1.4f },
		{ GAP_WINDOW, 2.74f, 0.0f, true, 1.2f },
	}, 1.0f, 1.7f },
	// L_SIDEHALL: all doors off one side of the hall
	{ {
		{ 0.0f, 0.0f, 1.6f, 8.6f, K_HALL },
		{ 1.6f, 0.0f, 6.0f, 4.0f, K_LIVING },
		{ 1.6f, 4.0f, 5.0f, 7.0f, K_KITCHEN },
		{ 1.6f, 7.0f, 5.8f, 11.0f, K_BED },
		{ -2.6f, 3.0f, 0.0f, 5.8f, K_BATH },
	}, {
		{ GAP_FRONT, 0.8f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 1.6f, 2.0f, false, 1.2f },
		{ GAP_DOORWAY, 1.6f, 5.5f, false, 1.1f },
		{ GAP_DOORWAY, 1.6f, 7.8f, false, 1.1f },
		{ GAP_DOORWAY, 0.0f, 4.4f, false, 1.1f },
		{ GAP_WINDOW, 3.8f, 0.0f, true, 1.6f },
		{ GAP_WINDOW, 5.0f, 5.5f, false, 1.2f },
		{ GAP_WINDOW, 5.8f, 9.0f, false, 1.4f },
	}, 0.8f, 1.7f },
	// L_TWOBED: two bedrooms round one room
	{ {
		{ 0.0f, 0.0f, 6.0f, 5.6f, K_LIVING_KITCHEN },
		{ 2.4f, 5.6f, 6.0f, 9.2f, K_BED },
		{ 6.0f, 0.0f, 9.4f, 3.8f, K_BED },
		{ 0.0f, 5.6f, 2.4f, 8.2f, K_BATH },
	}, {
		{ GAP_FRONT, 1.2f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 5.28f, 5.6f, true, 1.1f },
		{ GAP_DOORWAY, 6.0f, 3.17f, false, 1.1f },
		{ GAP_DOORWAY, 1.2f, 5.6f, true, 1.1f },
		{ GAP_WINDOW, 4.32f, 0.0f, true, 1.6f },
		{ GAP_WINDOW, 6.0f, 7.4f, false, 1.3f },
		{ GAP_WINDOW, 9.4f, 1.9f, false, 1.4f },
	}, 1.2f, 1.7f },
	// L_CORNER: kitchen round the corner
	{ {
		{ 0.0f, 0.0f, 4.6f, 4.6f, K_LIVING },
		{ -3.2f, 0.6f, 0.0f, 3.8f, K_KITCHEN },
		{ 0.0f, 4.6f, 4.0f, 8.4f, K_BED },
		{ -2.6f, 4.6f, 0.0f, 7.2f, K_BATH },
	}, {
		{ GAP_FRONT, 1.2f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 0.0f, 2.2f, false, 1.2f },
		{ GAP_DOORWAY, 2.0f, 4.6f, true, 1.1f },
		{ GAP_DOORWAY, 0.0f, 5.9f, false, 1.1f },
		{ GAP_WINDOW, 4.6f, 2.3f, false, 1.6f },
		{ GAP_WINDOW, -1.6f, 0.6f, true, 1.1f },
		{ GAP_WINDOW, 2.0f, 8.4f, true, 1.4f },
	}, 1.2f, 1.7f },
	// L_LODGER: two rooms to let
	{ {
		{ 0.0f, 0.0f, 1.7f, 7.0f, K_HALL },
		{ 1.7f, 0.0f, 6.6f, 4.8f, K_LIVING_KITCHEN },
		{ -3.8f, 0.0f, 0.0f, 3.6f, K_BED },
		{ -3.8f, 3.6f, 0.0f, 7.2f, K_BED },
		{ 1.7f, 4.8f, 4.3f, 7.4f, K_BATH },
	}, {
		{ GAP_FRONT, 0.85f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 1.7f, 2.4f, false, 1.3f },
		{ GAP_DOORWAY, 0.0f, 1.8f, false, 1.1f },
		{ GAP_DOORWAY, 0.0f, 5.3f, false, 1.1f },
		{ GAP_DOORWAY, 1.7f, 5.9f, false, 1.1f },
		{ GAP_WINDOW, 4.64f, 0.0f, true, 1.7f },
		{ GAP_WINDOW, 6.6f, 2.4f, false, 1.4f },
		{ GAP_WINDOW, -3.8f, 1.8f, false, 1.3f },
		{ GAP_WINDOW, -3.8f, 5.4f, false, 1.3f },
	}, 0.85f, 1.7f },
	// L_PORCHROOM: a store beside the kitchen
	{ {
		{ -2.4f, 0.0f, 3.2f, 5.2f, K_LIVING_KITCHEN },
		{ 3.2f, 0.8f, 5.6f, 3.4f, K_STORE },
		{ -2.4f, 5.2f, 1.4f, 8.8f, K_BED },
		{ 1.4f, 5.2f, 3.8f, 7.8f, K_BATH },
	}, {
		{ GAP_FRONT, -1.2f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 3.2f, 1.58f, false, 1.1f },
		{ GAP_DOORWAY, 0.77f, 5.2f, true, 1.1f },
		{ GAP_DOORWAY, 2.03f, 5.2f, true, 1.1f },
		{ GAP_WINDOW, 1.52f, 0.0f, true, 1.5f },
		{ GAP_WINDOW, -0.5f, 8.8f, true, 1.3f },
		{ GAP_WINDOW, -2.4f, 7.0f, false, 1.2f },
	}, -1.2f, 1.7f },
	// L_LONGROOM: bed at the far end
	{ {
		{ 0.0f, 0.0f, 4.4f, 8.4f, K_STUDIO },
		{ 4.4f, 5.4f, 7.0f, 8.2f, K_BATH },
		{ 4.4f, 1.2f, 7.2f, 4.6f, K_KITCHEN },
	}, {
		{ GAP_FRONT, 1.0f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 4.4f, 6.8f, false, 1.1f },
		{ GAP_DOORWAY, 4.4f, 2.9f, false, 1.3f },
		{ GAP_WINDOW, 3.08f, 0.0f, true, 1.5f },
		{ GAP_WINDOW, 2.2f, 8.4f, true, 1.5f },
		{ GAP_WINDOW, 7.2f, 2.9f, false, 1.1f },
	}, 1.0f, 1.7f },
	// L_BACKYARD: kitchen at the back
	{ {
		{ 0.0f, 0.0f, 4.6f, 4.4f, K_LIVING },
		{ 0.0f, 4.4f, 4.6f, 7.4f, K_KITCHEN },
		{ 4.6f, 3.4f, 8.4f, 7.4f, K_BED },
		{ 4.6f, 0.6f, 7.0f, 3.4f, K_BATH },
	}, {
		{ GAP_FRONT, 1.0f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 2.3f, 4.4f, true, 1.3f },
		{ GAP_DOORWAY, 4.6f, 5.9f, false, 1.1f },
		{ GAP_DOORWAY, 4.6f, 2.0f, false, 1.1f },
		{ GAP_WINDOW, 3.22f, 0.0f, true, 1.5f },
		{ GAP_WINDOW, 2.3f, 7.4f, true, 1.4f },
		{ GAP_WINDOW, 6.5f, 7.4f, true, 1.4f },
		{ GAP_WINDOW, 8.4f, 5.4f, false, 1.3f },
	}, 1.0f, 1.7f },
	// L_SPLIT: two small bedrooms side by side
	{ {
		{ 0.0f, 0.0f, 6.6f, 4.2f, K_LIVING_KITCHEN },
		{ 0.0f, 4.2f, 3.3f, 8.0f, K_BED },
		{ 3.3f, 4.2f, 6.6f, 8.0f, K_BED },
		{ 6.6f, 1.0f, 9.2f, 3.8f, K_BATH },
	}, {
		{ GAP_FRONT, 1.2f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 1.65f, 4.2f, true, 1.1f },
		{ GAP_DOORWAY, 4.95f, 4.2f, true, 1.1f },
		{ GAP_DOORWAY, 6.6f, 2.4f, false, 1.1f },
		{ GAP_WINDOW, 4.36f, 0.0f, true, 1.8f },
		{ GAP_WINDOW, 1.65f, 8.0f, true, 1.3f },
		{ GAP_WINDOW, 4.95f, 8.0f, true, 1.3f },
	}, 1.2f, 1.7f },
	// L_CROSS: a passage through the middle
	{ {
		{ -1.0f, 0.0f, 1.0f, 9.4f, K_HALL },
		{ 1.0f, 0.0f, 6.4f, 4.8f, K_LIVING },
		{ 1.0f, 4.8f, 5.0f, 8.6f, K_KITCHEN },
		{ -5.0f, 0.0f, -1.0f, 4.2f, K_BED },
		{ -3.6f, 4.2f, -1.0f, 6.8f, K_BATH },
		{ -5.0f, 6.8f, -1.0f, 10.6f, K_BED },
	}, {
		{ GAP_FRONT, 0.0f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 1.0f, 2.4f, false, 1.4f },
		{ GAP_DOORWAY, 1.0f, 6.7f, false, 1.1f },
		{ GAP_DOORWAY, -1.0f, 2.1f, false, 1.1f },
		{ GAP_DOORWAY, -1.0f, 5.5f, false, 1.1f },
		{ GAP_DOORWAY, -1.0f, 8.1f, false, 1.1f },
		{ GAP_WINDOW, 3.7f, 0.0f, true, 1.8f },
		{ GAP_WINDOW, 6.4f, 2.4f, false, 1.6f },
		{ GAP_WINDOW, 5.0f, 6.7f, false, 1.2f },
		{ GAP_WINDOW, -3.0f, 0.0f, true, 1.4f },
		{ GAP_WINDOW, -3.0f, 10.6f, true, 1.4f },
	}, 0.0f, 1.7f },
	// L_RAILROAD: three in a row and a passage beside
	{ {
		{ 0.0f, 0.0f, 4.6f, 4.8f, K_LIVING },
		{ 0.0f, 4.8f, 4.6f, 8.4f, K_DINING },
		{ 0.0f, 8.4f, 4.6f, 11.4f, K_KITCHEN },
		{ 4.6f, 2.0f, 6.0f, 11.4f, K_HALL },
		{ 6.0f, 2.0f, 8.6f, 4.8f, K_BATH },
		{ 6.0f, 4.8f, 10.0f, 8.8f, K_BED },
		{ 6.0f, 8.8f, 10.0f, 12.6f, K_BED },
	}, {
		{ GAP_FRONT, 1.1f, 0.0f, true, 1.0f },
		{ GAP_OPEN, 2.3f, 4.8f, true, 2.2f },
		{ GAP_DOORWAY, 2.3f, 8.4f, true, 1.4f },
		{ GAP_DOORWAY, 4.6f, 3.4f, false, 1.1f },
		{ GAP_DOORWAY, 6.0f, 3.4f, false, 1.1f },
		{ GAP_DOORWAY, 6.0f, 6.8f, false, 1.1f },
		{ GAP_DOORWAY, 6.0f, 10.1f, false, 1.1f },
		{ GAP_WINDOW, 3.22f, 0.0f, true, 1.7f },
		{ GAP_WINDOW, 0.0f, 2.4f, false, 1.6f },
		{ GAP_WINDOW, 2.3f, 11.4f, true, 1.4f },
		{ GAP_WINDOW, 10.0f, 6.8f, false, 1.5f },
		{ GAP_WINDOW, 10.0f, 10.7f, false, 1.5f },
	}, 1.1f, 1.7f },
	// L_GALLERY: a wide hall in front
	{ {
		{ 0.0f, 0.0f, 7.6f, 1.9f, K_HALL },
		{ 0.0f, 1.9f, 5.0f, 7.2f, K_LIVING },
		{ 5.0f, 1.9f, 8.8f, 5.4f, K_KITCHEN },
		{ -4.2f, 0.0f, 0.0f, 3.8f, K_BED },
		{ -2.8f, 3.8f, 0.0f, 6.6f, K_BATH },
		{ 5.0f, 5.4f, 9.2f, 9.4f, K_BED },
	}, {
		{ GAP_FRONT, 3.8f, 0.0f, true, 1.1f },
		{ GAP_OPEN, 2.5f, 1.9f, true, 2.2f },
		{ GAP_DOORWAY, 6.3f, 1.9f, true, 1.3f },
		{ GAP_DOORWAY, 0.0f, 0.95f, false, 1.1f },
		{ GAP_DOORWAY, -1.4f, 3.8f, true, 1.1f },
		{ GAP_DOORWAY, 5.0f, 6.3f, false, 1.1f },
		{ GAP_WINDOW, 1.22f, 0.0f, true, 1.5f },
		{ GAP_WINDOW, 2.5f, 7.2f, true, 1.8f },
		{ GAP_WINDOW, 8.8f, 3.65f, false, 1.3f },
		{ GAP_WINDOW, -4.2f, 1.9f, false, 1.4f },
		{ GAP_WINDOW, 9.2f, 7.4f, false, 1.5f },
	}, 3.8f, 1.15f },
	// L_PATIO: round three sides of a yard
	{ {
		{ 0.0f, 0.0f, 5.0f, 5.6f, K_LIVING },
		{ 5.0f, 0.0f, 8.6f, 4.0f, K_DINING },
		{ 8.6f, 0.0f, 11.8f, 4.4f, K_KITCHEN },
		{ 0.0f, 5.6f, 1.8f, 11.4f, K_HALL },
		{ -4.2f, 5.6f, 0.0f, 9.6f, K_BED },
		{ -2.8f, 9.6f, 0.0f, 12.2f, K_BATH },
		{ 1.8f, 7.6f, 6.2f, 11.6f, K_BED },
	}, {
		{ GAP_FRONT, 1.2f, 0.0f, true, 1.0f },
		{ GAP_OPEN, 5.0f, 2.0f, false, 2.0f },
		{ GAP_DOORWAY, 8.6f, 2.0f, false, 1.4f },
		{ GAP_DOORWAY, 0.9f, 5.6f, true, 1.2f },
		{ GAP_DOORWAY, 0.0f, 7.6f, false, 1.1f },
		{ GAP_DOORWAY, 0.0f, 10.5f, false, 1.1f },
		{ GAP_DOORWAY, 1.8f, 9.5f, false, 1.1f },
		{ GAP_WINDOW, 3.4f, 0.0f, true, 1.8f },
		{ GAP_WINDOW, 6.8f, 4.0f, true, 1.6f },
		{ GAP_WINDOW, 10.2f, 0.0f, true, 1.3f },
		{ GAP_WINDOW, -4.2f, 7.6f, false, 1.5f },
		{ GAP_WINDOW, 4.0f, 7.6f, true, 1.5f },
	}, 1.2f, 1.7f },
	// L_STUDIO: a workroom behind the living room
	{ {
		{ 0.0f, 0.0f, 6.2f, 5.0f, K_LIVING },
		{ 6.2f, 1.0f, 9.4f, 5.0f, K_KITCHEN },
		{ 0.0f, 5.0f, 3.4f, 8.4f, K_STUDY },
		{ 3.4f, 5.0f, 7.6f, 9.2f, K_BED },
		{ 7.6f, 5.0f, 10.2f, 7.8f, K_BATH },
	}, {
		{ GAP_FRONT, 1.2f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 6.2f, 3.0f, false, 1.4f },
		{ GAP_DOORWAY, 1.7f, 5.0f, true, 1.2f },
		{ GAP_DOORWAY, 4.8f, 5.0f, true, 1.1f },
		{ GAP_DOORWAY, 7.6f, 6.4f, false, 1.1f },
		{ GAP_WINDOW, 4.09f, 0.0f, true, 2.2f },
		{ GAP_WINDOW, 0.0f, 2.5f, false, 1.6f },
		{ GAP_WINDOW, 1.7f, 8.4f, true, 1.4f },
		{ GAP_WINDOW, 5.5f, 9.2f, true, 1.5f },
	}, 1.2f, 1.7f },
	// L_TWOWAY: eat on one side, sit on the other
	{ {
		{ 0.0f, 0.0f, 2.0f, 5.0f, K_HALL },
		{ 2.0f, 0.0f, 7.4f, 5.0f, K_LIVING },
		{ -3.6f, 0.0f, 0.0f, 3.6f, K_DINING },
		{ -3.6f, 3.6f, 0.0f, 7.0f, K_KITCHEN },
		{ 0.0f, 5.0f, 4.2f, 9.2f, K_BED },
		{ 4.2f, 5.0f, 6.8f, 7.8f, K_BATH },
	}, {
		{ GAP_FRONT, 1.0f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 2.0f, 2.5f, false, 1.5f },
		{ GAP_DOORWAY, 0.0f, 1.8f, false, 1.4f },
		{ GAP_DOORWAY, -1.8f, 3.6f, true, 1.3f },
		{ GAP_DOORWAY, 1.0f, 5.0f, true, 1.1f },
		{ GAP_DOORWAY, 4.2f, 6.4f, false, 1.1f },
		{ GAP_WINDOW, 4.7f, 0.0f, true, 2.0f },
		{ GAP_WINDOW, 7.4f, 2.5f, false, 1.6f },
		{ GAP_WINDOW, -1.8f, 0.0f, true, 1.5f },
		{ GAP_WINDOW, -3.6f, 5.3f, false, 1.2f },
		{ GAP_WINDOW, 2.1f, 9.2f, true, 1.5f },
	}, 1.0f, 1.7f },
	// L_ZIGZAG: one step aside after the other
	{ {
		{ 0.0f, 0.0f, 1.8f, 4.0f, K_HALL },
		{ 1.8f, 1.0f, 7.4f, 6.2f, K_LIVING },
		{ 7.4f, 2.4f, 10.6f, 6.2f, K_KITCHEN },
		{ 0.0f, 4.0f, 1.8f, 9.4f, K_HALL },
		{ -2.8f, 4.4f, 0.0f, 7.2f, K_BATH },
		{ 1.8f, 6.2f, 6.0f, 10.2f, K_BED },
		{ -3.0f, 9.4f, 1.8f, 13.4f, K_BED },
	}, {
		{ GAP_FRONT, 0.9f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 1.8f, 2.5f, false, 1.5f },
		{ GAP_DOORWAY, 7.4f, 4.3f, false, 1.4f },
		{ GAP_OPEN, 0.9f, 4.0f, true, 1.3f },
		{ GAP_DOORWAY, 0.0f, 5.8f, false, 1.1f },
		{ GAP_DOORWAY, 1.8f, 7.8f, false, 1.1f },
		{ GAP_DOORWAY, 0.9f, 9.4f, true, 1.1f },
		{ GAP_WINDOW, 4.6f, 1.0f, true, 2.0f },
		{ GAP_WINDOW, 10.6f, 4.3f, false, 1.3f },
		{ GAP_WINDOW, 6.0f, 8.2f, false, 1.5f },
		{ GAP_WINDOW, -3.0f, 11.4f, false, 1.5f },
	}, 0.9f, 1.7f },
	// L_BOWTIE: rooms on all sides of a small hall
	{ {
		{ -5.2f, 0.0f, 0.0f, 5.2f, K_LIVING },
		{ 0.0f, 0.8f, 3.6f, 4.4f, K_KITCHEN },
		{ -1.6f, 5.2f, 1.6f, 6.9f, K_HALL },
		{ -5.8f, 5.2f, -1.6f, 9.2f, K_BED },
		{ 1.6f, 4.4f, 5.6f, 8.4f, K_BED },
		{ -1.4f, 6.9f, 1.4f, 9.6f, K_BATH },
	}, {
		{ GAP_FRONT, -1.4f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 0.0f, 2.6f, false, 1.4f },
		{ GAP_DOORWAY, -0.8f, 5.2f, true, 1.1f },
		{ GAP_DOORWAY, -1.6f, 6.05f, false, 1.1f },
		{ GAP_DOORWAY, 1.6f, 6.05f, false, 1.1f },
		{ GAP_DOORWAY, 0.0f, 6.9f, true, 1.1f },
		{ GAP_WINDOW, -3.38f, 0.0f, true, 2.0f },
		{ GAP_WINDOW, -5.2f, 2.6f, false, 1.6f },
		{ GAP_WINDOW, 3.6f, 2.6f, false, 1.2f },
		{ GAP_WINDOW, -5.8f, 7.2f, false, 1.5f },
		{ GAP_WINDOW, 5.6f, 6.4f, false, 1.5f },
	}, -1.4f, 1.7f },
	// L_ARTIST: one big room to work in
	{ {
		{ 0.0f, 0.0f, 8.0f, 6.0f, K_LIVING },
		{ 8.0f, 0.6f, 11.0f, 4.0f, K_KITCHEN },
		{ 0.0f, 6.0f, 4.4f, 10.0f, K_BED },
		{ 4.4f, 6.0f, 6.8f, 8.7f, K_BATH },
		{ 6.8f, 6.0f, 9.6f, 8.7f, K_STORE },
	}, {
		{ GAP_FRONT, 1.4f, 0.0f, true, 1.1f },
		{ GAP_DOORWAY, 8.0f, 2.3f, false, 1.4f },
		{ GAP_DOORWAY, 2.2f, 6.0f, true, 1.2f },
		{ GAP_DOORWAY, 5.6f, 6.0f, true, 1.1f },
		{ GAP_DOORWAY, 7.4f, 6.0f, true, 1.0f },
		{ GAP_WINDOW, 5.28f, 0.0f, true, 2.8f },
		{ GAP_WINDOW, 0.0f, 3.0f, false, 2.4f },
		{ GAP_WINDOW, 9.5f, 0.6f, true, 1.2f },
		{ GAP_WINDOW, 2.2f, 10.0f, true, 1.6f },
	}, 1.4f, 1.7f },
	// L_COURT: the bedrooms to the street
	{ {
		{ 0.0f, 0.0f, 2.2f, 3.4f, K_HALL },
		{ -5.4f, 3.4f, 2.2f, 8.4f, K_LIVING },
		{ 2.2f, 3.4f, 5.8f, 7.6f, K_KITCHEN },
		{ 2.2f, -0.6f, 6.4f, 3.4f, K_BED },
		{ -4.4f, -0.4f, 0.0f, 3.4f, K_BED },
		{ -3.2f, 8.4f, -0.4f, 11.1f, K_BATH },
	}, {
		{ GAP_FRONT, 1.1f, 0.0f, true, 1.0f },
		{ GAP_OPEN, 1.1f, 3.4f, true, 1.6f },
		{ GAP_DOORWAY, 2.2f, 5.5f, false, 1.4f },
		{ GAP_DOORWAY, 2.2f, 1.7f, false, 1.1f },
		{ GAP_DOORWAY, 0.0f, 1.7f, false, 1.1f },
		{ GAP_DOORWAY, -1.8f, 8.4f, true, 1.1f },
		{ GAP_WINDOW, 0.68f, 8.4f, true, 2.2f },
		{ GAP_WINDOW, 5.8f, 5.5f, false, 1.3f },
		{ GAP_WINDOW, 4.3f, -0.6f, true, 1.6f },
		{ GAP_WINDOW, -2.2f, -0.4f, true, 1.6f },
	}, 1.1f, 1.7f },
	// L_TERRACE: windows all along the front
	{ {
		{ 0.0f, 0.0f, 8.4f, 5.6f, K_LIVING },
		{ 8.4f, 0.0f, 12.2f, 5.6f, K_DINING },
		{ 12.2f, 0.6f, 15.4f, 5.0f, K_KITCHEN },
		{ 3.0f, 5.6f, 5.0f, 11.0f, K_HALL },
		{ -1.4f, 5.6f, 3.0f, 10.0f, K_BED },
		{ 5.0f, 5.6f, 9.4f, 10.0f, K_BED },
		{ 2.6f, 11.0f, 5.4f, 13.8f, K_BATH },
	}, {
		{ GAP_FRONT, 1.4f, 0.0f, true, 1.2f },
		{ GAP_OPEN, 8.4f, 2.8f, false, 3.2f },
		{ GAP_DOORWAY, 12.2f, 2.8f, false, 1.4f },
		{ GAP_DOORWAY, 4.0f, 5.6f, true, 1.3f },
		{ GAP_DOORWAY, 3.0f, 7.8f, false, 1.1f },
		{ GAP_DOORWAY, 5.0f, 7.8f, false, 1.1f },
		{ GAP_DOORWAY, 4.0f, 11.0f, true, 1.1f },
		{ GAP_WINDOW, 5.54f, 0.0f, true, 3.4f },
		{ GAP_WINDOW, 10.3f, 0.0f, true, 2.2f },
		{ GAP_WINDOW, 15.4f, 2.8f, false, 1.4f },
		{ GAP_WINDOW, -0.08f, 10.0f, true, 1.6f },
		{ GAP_WINDOW, 7.2f, 10.0f, true, 1.7f },
		{ GAP_WINDOW, -1.4f, 7.8f, false, 1.5f },
	}, 1.4f, 1.7f },
	// L_PANORAMA: a short hall, then glass
	{ {
		{ -1.4f, 0.0f, 1.4f, 3.0f, K_HALL },
		{ -7.0f, 3.0f, 3.4f, 9.0f, K_LIVING },
		{ 3.4f, 3.0f, 7.4f, 9.0f, K_DINING },
		{ 1.4f, -0.6f, 5.4f, 3.0f, K_KITCHEN },
		{ -6.4f, -1.4f, -1.4f, 3.0f, K_BED },
		{ -10.0f, 3.6f, -7.0f, 7.0f, K_BATH },
	}, {
		{ GAP_FRONT, 0.0f, 0.0f, true, 1.1f },
		{ GAP_OPEN, 0.0f, 3.0f, true, 1.9f },
		{ GAP_OPEN, 3.4f, 6.0f, false, 3.4f },
		{ GAP_DOORWAY, 1.4f, 1.5f, false, 1.3f },
		{ GAP_DOORWAY, -1.4f, 1.5f, false, 1.2f },
		{ GAP_DOORWAY, -7.0f, 5.3f, false, 1.1f },
		{ GAP_WINDOW, -3.88f, 9.0f, true, 3.6f },
		{ GAP_WINDOW, 1.11f, 9.0f, true, 2.4f },
		{ GAP_WINDOW, 5.4f, 9.0f, true, 2.4f },
		{ GAP_WINDOW, 7.4f, 6.0f, false, 2.4f },
		{ GAP_WINDOW, 3.4f, -0.6f, true, 1.4f },
		{ GAP_WINDOW, -6.4f, 0.8f, false, 2.0f },
	}, 0.0f, 1.7f },
	// L_SPLITBED: a bedroom at either end
	{ {
		{ 0.0f, 0.0f, 2.0f, 6.6f, K_HALL },
		{ 2.0f, 0.0f, 8.6f, 6.0f, K_LIVING },
		{ 2.0f, 6.0f, 6.0f, 9.8f, K_KITCHEN },
		{ -5.0f, -0.4f, 0.0f, 4.0f, K_BED },
		{ -3.4f, 4.0f, 0.0f, 7.0f, K_BATH },
		{ 6.0f, 6.0f, 10.6f, 10.4f, K_BED },
		{ 10.6f, 6.4f, 13.2f, 9.2f, K_BATH },
	}, {
		{ GAP_FRONT, 1.0f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 2.0f, 3.0f, false, 1.6f },
		{ GAP_DOORWAY, 4.0f, 6.0f, true, 1.5f },
		{ GAP_DOORWAY, 0.0f, 2.0f, false, 1.2f },
		{ GAP_DOORWAY, 0.0f, 5.3f, false, 1.1f },
		{ GAP_DOORWAY, 7.3f, 6.0f, true, 1.2f },
		{ GAP_DOORWAY, 10.6f, 7.8f, false, 1.1f },
		{ GAP_WINDOW, 5.3f, 0.0f, true, 2.6f },
		{ GAP_WINDOW, 8.6f, 3.0f, false, 2.0f },
		{ GAP_WINDOW, 4.0f, 9.8f, true, 1.4f },
		{ GAP_WINDOW, -5.0f, 1.8f, false, 1.8f },
		{ GAP_WINDOW, 8.3f, 10.4f, true, 1.8f },
	}, 1.0f, 1.7f },
	// L_LIBRARY: a study across from the living room
	{ {
		{ -1.2f, 0.0f, 1.2f, 8.6f, K_HALL },
		{ 1.2f, 0.0f, 6.0f, 4.6f, K_STUDY },
		{ -7.4f, 0.0f, -1.2f, 6.0f, K_LIVING },
		{ 1.2f, 4.6f, 5.6f, 8.6f, K_KITCHEN },
		{ -6.4f, 6.0f, -1.2f, 10.0f, K_DINING },
		{ -1.2f, 8.6f, 3.6f, 12.8f, K_BED },
		{ 3.6f, 8.6f, 6.6f, 11.4f, K_BATH },
	}, {
		{ GAP_FRONT, 0.0f, 0.0f, true, 1.1f },
		{ GAP_DOORWAY, 1.2f, 2.3f, false, 1.3f },
		{ GAP_OPEN, -1.2f, 3.0f, false, 2.0f },
		{ GAP_DOORWAY, 1.2f, 6.6f, false, 1.2f },
		{ GAP_OPEN, -3.8f, 6.0f, true, 2.2f },
		{ GAP_DOORWAY, 0.0f, 8.6f, true, 1.2f },
		{ GAP_DOORWAY, 3.6f, 10.0f, false, 1.1f },
		{ GAP_WINDOW, 3.6f, 0.0f, true, 2.0f },
		{ GAP_WINDOW, -4.3f, 0.0f, true, 2.4f },
		{ GAP_WINDOW, -7.4f, 3.0f, false, 2.2f },
		{ GAP_WINDOW, 5.6f, 6.6f, false, 1.4f },
		{ GAP_WINDOW, -3.8f, 10.0f, true, 2.0f },
		{ GAP_WINDOW, 1.2f, 12.8f, true, 1.8f },
	}, 0.0f, 1.7f },
	// L_SUNROOM: a dining room full of sun
	{ {
		{ 0.0f, 0.0f, 6.4f, 6.0f, K_LIVING },
		{ 6.4f, 2.0f, 10.4f, 7.0f, K_DINING },
		{ 6.4f, -1.4f, 10.4f, 2.0f, K_KITCHEN },
		{ 0.0f, 6.0f, 4.6f, 10.4f, K_BED },
		{ 4.6f, 7.0f, 7.4f, 9.8f, K_BATH },
		{ -4.0f, 1.0f, 0.0f, 5.0f, K_STUDY },
	}, {
		{ GAP_FRONT, 1.4f, 0.0f, true, 1.1f },
		{ GAP_OPEN, 6.4f, 4.0f, false, 2.6f },
		{ GAP_DOORWAY, 8.4f, 2.0f, true, 1.5f },
		{ GAP_DOORWAY, 2.3f, 6.0f, true, 1.2f },
		{ GAP_DOORWAY, 4.6f, 8.4f, false, 1.1f },
		{ GAP_DOORWAY, 0.0f, 3.0f, false, 1.2f },
		{ GAP_WINDOW, 4.22f, 0.0f, true, 2.2f },
		{ GAP_WINDOW, 8.8f, 7.0f, true, 2.4f },
		{ GAP_WINDOW, 10.4f, 4.5f, false, 2.4f },
		{ GAP_WINDOW, 8.4f, -1.4f, true, 1.5f },
		{ GAP_WINDOW, 2.3f, 10.4f, true, 1.8f },
		{ GAP_WINDOW, -4.0f, 3.0f, false, 1.6f },
	}, 1.4f, 1.7f },
	// L_DUPLEX: two bedrooms and room to spare
	{ {
		{ 0.0f, 0.0f, 2.4f, 9.4f, K_HALL },
		{ 2.4f, 0.0f, 9.0f, 5.8f, K_LIVING },
		{ 2.4f, 5.8f, 6.8f, 9.6f, K_DINING },
		{ 6.8f, 5.8f, 10.4f, 9.6f, K_KITCHEN },
		{ -4.8f, 0.0f, 0.0f, 4.4f, K_BED },
		{ -3.2f, 4.4f, 0.0f, 7.2f, K_BATH },
		{ -4.6f, 7.2f, 0.0f, 11.4f, K_BED },
	}, {
		{ GAP_FRONT, 1.2f, 0.0f, true, 1.1f },
		{ GAP_OPEN, 2.4f, 2.9f, false, 2.2f },
		{ GAP_OPEN, 4.6f, 5.8f, true, 2.2f },
		{ GAP_DOORWAY, 6.8f, 7.7f, false, 1.4f },
		{ GAP_DOORWAY, 0.0f, 2.2f, false, 1.2f },
		{ GAP_DOORWAY, 0.0f, 5.8f, false, 1.1f },
		{ GAP_DOORWAY, 0.0f, 8.3f, false, 1.2f },
		{ GAP_WINDOW, 5.7f, 0.0f, true, 2.8f },
		{ GAP_WINDOW, 9.0f, 2.9f, false, 2.0f },
		{ GAP_WINDOW, 4.6f, 9.6f, true, 1.8f },
		{ GAP_WINDOW, 8.6f, 9.6f, true, 1.4f },
		{ GAP_WINDOW, -2.4f, 0.0f, true, 1.8f },
		{ GAP_WINDOW, -2.3f, 11.4f, true, 1.8f },
	}, 1.2f, 1.7f },
	// L_ATRIUM: through the hall to the garden side
	{ {
		{ -3.0f, 0.0f, 3.0f, 5.0f, K_HALL },
		{ -4.4f, 5.0f, 4.4f, 11.0f, K_LIVING },
		{ 4.4f, 5.0f, 8.4f, 9.6f, K_KITCHEN },
		{ 3.0f, 0.2f, 7.4f, 5.0f, K_DINING },
		{ -7.6f, 0.0f, -3.0f, 4.8f, K_BED },
		{ -9.0f, 5.0f, -4.4f, 9.4f, K_BED },
		{ -7.4f, 9.4f, -4.4f, 12.2f, K_BATH },
	}, {
		{ GAP_FRONT, 0.0f, 0.0f, true, 1.4f },
		{ GAP_OPEN, 0.0f, 5.0f, true, 2.8f },
		{ GAP_DOORWAY, 4.4f, 7.3f, false, 1.4f },
		{ GAP_OPEN, 3.0f, 2.6f, false, 2.0f },
		{ GAP_DOORWAY, 6.2f, 5.0f, true, 1.3f },
		{ GAP_DOORWAY, -3.0f, 2.4f, false, 1.2f },
		{ GAP_DOORWAY, -4.4f, 7.2f, false, 1.2f },
		{ GAP_DOORWAY, -5.9f, 9.4f, true, 1.1f },
		{ GAP_WINDOW, -1.76f, 11.0f, true, 3.0f },
		{ GAP_WINDOW, 2.64f, 11.0f, true, 2.2f },
		{ GAP_WINDOW, 8.4f, 7.3f, false, 1.6f },
		{ GAP_WINDOW, 5.2f, 0.2f, true, 2.0f },
		{ GAP_WINDOW, -5.3f, 0.0f, true, 2.0f },
		{ GAP_WINDOW, -9.0f, 7.2f, false, 1.8f },
	}, 0.0f, 1.9f },
	// L_GARDEN: all doors off the big room
	{ {
		{ 0.0f, 0.0f, 7.0f, 5.4f, K_LIVING_KITCHEN },
		{ 0.0f, 5.4f, 4.0f, 9.4f, K_BED },
		{ 7.0f, 0.0f, 11.0f, 3.8f, K_BED },
		{ 4.0f, 5.4f, 6.8f, 8.2f, K_BATH },
		{ 7.0f, 3.8f, 10.4f, 7.2f, K_STUDY },
	}, {
		{ GAP_FRONT, 1.4f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 2.0f, 5.4f, true, 1.1f },
		{ GAP_DOORWAY, 7.0f, 1.9f, false, 1.1f },
		{ GAP_DOORWAY, 5.4f, 5.4f, true, 1.1f },
		{ GAP_DOORWAY, 7.0f, 4.68f, false, 1.1f },
		{ GAP_WINDOW, 4.62f, 0.0f, true, 2.4f },
		{ GAP_WINDOW, 0.0f, 2.7f, false, 1.6f },
		{ GAP_WINDOW, 2.0f, 9.4f, true, 1.5f },
		{ GAP_WINDOW, 11.0f, 1.9f, false, 1.5f },
		{ GAP_WINDOW, 10.4f, 5.5f, false, 1.4f },
	}, 1.4f, 1.7f },
	// L_ESTATE: a back passage to the private rooms
	{ {
		{ -3.4f, 0.0f, 3.4f, 7.0f, K_HALL },
		{ 3.4f, -1.0f, 12.4f, 7.0f, K_LIVING },
		{ -10.0f, 0.0f, -3.4f, 5.6f, K_DINING },
		{ -10.0f, 5.6f, -5.4f, 10.6f, K_KITCHEN },
		{ -5.4f, 7.0f, 5.2f, 9.0f, K_HALL },
		{ -5.4f, 9.0f, -0.2f, 14.2f, K_BED },
		{ -0.2f, 9.0f, 5.2f, 13.6f, K_STUDY },
		{ 5.2f, 7.0f, 11.0f, 12.4f, K_BED },
		{ 11.0f, 7.6f, 14.4f, 11.0f, K_BATH },
	}, {
		{ GAP_FRONT, 0.0f, 0.0f, true, 1.6f },
		{ GAP_OPEN, 3.4f, 3.5f, false, 3.0f },
		{ GAP_OPEN, -3.4f, 2.8f, false, 2.2f },
		{ GAP_DOORWAY, -7.7f, 5.6f, true, 1.4f },
		{ GAP_OPEN, 0.0f, 7.0f, true, 2.6f },
		{ GAP_DOORWAY, -5.4f, 8.0f, false, 1.3f },
		{ GAP_DOORWAY, -2.8f, 9.0f, true, 1.4f },
		{ GAP_DOORWAY, 2.5f, 9.0f, true, 1.4f },
		{ GAP_DOORWAY, 5.2f, 8.0f, false, 1.4f },
		{ GAP_DOORWAY, 11.0f, 9.3f, false, 1.2f },
		{ GAP_WINDOW, 7.9f, -1.0f, true, 3.4f },
		{ GAP_WINDOW, 12.4f, 3.0f, false, 2.8f },
		{ GAP_WINDOW, -6.7f, 0.0f, true, 2.6f },
		{ GAP_WINDOW, -10.0f, 8.1f, false, 1.8f },
		{ GAP_WINDOW, -2.8f, 14.2f, true, 2.2f },
		{ GAP_WINDOW, 2.5f, 13.6f, true, 2.2f },
		{ GAP_WINDOW, 8.1f, 12.4f, true, 2.2f },
	}, 0.0f, 1.9f },
	// L_VERANDA: the great room across the whole back
	{ {
		{ -2.0f, 0.0f, 2.0f, 4.6f, K_HALL },
		{ -7.6f, 4.6f, 7.6f, 11.2f, K_LIVING },
		{ -7.0f, -0.2f, -2.0f, 4.6f, K_STUDY },
		{ 2.0f, -0.2f, 7.0f, 4.6f, K_DINING },
		{ 7.0f, 0.4f, 11.4f, 4.6f, K_KITCHEN },
		{ 7.6f, 4.6f, 13.0f, 10.0f, K_BED },
		{ 13.0f, 5.4f, 16.0f, 8.8f, K_BATH },
		{ -13.0f, 4.6f, -7.6f, 10.0f, K_BED },
		{ -11.0f, 1.2f, -7.0f, 4.6f, K_BATH },
	}, {
		{ GAP_FRONT, 0.0f, 0.0f, true, 1.6f },
		{ GAP_OPEN, 0.0f, 4.6f, true, 2.6f },
		{ GAP_DOORWAY, -2.0f, 2.3f, false, 1.4f },
		{ GAP_OPEN, 2.0f, 2.3f, false, 1.8f },
		{ GAP_DOORWAY, 7.0f, 2.5f, false, 1.4f },
		{ GAP_DOORWAY, 7.6f, 7.3f, false, 1.4f },
		{ GAP_DOORWAY, 13.0f, 7.1f, false, 1.2f },
		{ GAP_DOORWAY, -7.6f, 7.3f, false, 1.4f },
		{ GAP_DOORWAY, -9.3f, 4.6f, true, 1.2f },
		{ GAP_WINDOW, -3.8f, 11.2f, true, 3.4f },
		{ GAP_WINDOW, 3.8f, 11.2f, true, 3.4f },
		{ GAP_WINDOW, -4.5f, -0.2f, true, 2.2f },
		{ GAP_WINDOW, 4.5f, -0.2f, true, 2.2f },
		{ GAP_WINDOW, 10.3f, 10.0f, true, 2.4f },
		{ GAP_WINDOW, -10.3f, 10.0f, true, 2.4f },
		{ GAP_WINDOW, 9.2f, 0.4f, true, 1.6f },
	}, 0.0f, 1.9f },
	// L_CLUBHOUSE: a hall down one side, big rooms on the other
	{ {
		{ 0.0f, 0.0f, 3.2f, 9.0f, K_HALL },
		{ 3.2f, 0.0f, 12.0f, 7.2f, K_LIVING },
		{ 3.2f, 7.2f, 8.4f, 12.0f, K_DINING },
		{ 8.4f, 7.2f, 12.8f, 12.0f, K_KITCHEN },
		{ -5.6f, 0.0f, 0.0f, 5.2f, K_BED },
		{ -4.0f, 5.2f, 0.0f, 8.2f, K_BATH },
		{ -2.0f, 9.0f, 3.2f, 13.8f, K_BED },
	}, {
		{ GAP_FRONT, 1.6f, 0.0f, true, 1.5f },
		{ GAP_OPEN, 3.2f, 3.6f, false, 2.8f },
		{ GAP_OPEN, 5.8f, 7.2f, true, 2.4f },
		{ GAP_DOORWAY, 8.4f, 9.6f, false, 1.4f },
		{ GAP_DOORWAY, 0.0f, 2.6f, false, 1.4f },
		{ GAP_DOORWAY, 0.0f, 6.7f, false, 1.2f },
		{ GAP_DOORWAY, 1.6f, 9.0f, true, 1.4f },
		{ GAP_WINDOW, 7.6f, 0.0f, true, 3.4f },
		{ GAP_WINDOW, 12.0f, 3.6f, false, 2.8f },
		{ GAP_WINDOW, 5.8f, 12.0f, true, 2.2f },
		{ GAP_WINDOW, 10.6f, 12.0f, true, 1.6f },
		{ GAP_WINDOW, -2.8f, 0.0f, true, 2.0f },
		{ GAP_WINDOW, -5.6f, 2.6f, false, 2.0f },
		{ GAP_WINDOW, 0.6f, 13.8f, true, 2.2f },
	}, 1.6f, 1.9f },
	// L_HOUSE: study, dining room, one great bedroom
	{ {
		{ -1.8f, 0.0f, 1.8f, 7.2f, K_HALL },
		{ -7.4f, 0.0f, -1.8f, 5.0f, K_STUDY },
		{ 1.8f, -0.8f, 9.8f, 6.0f, K_LIVING },
		{ -1.8f, 7.2f, 3.6f, 12.0f, K_DINING },
		{ 3.6f, 7.0f, 8.4f, 11.4f, K_KITCHEN },
		{ -7.4f, 5.0f, -1.8f, 10.0f, K_BED },
		{ -10.8f, 6.0f, -7.4f, 9.4f, K_BATH },
	}, {
		{ GAP_FRONT, 0.0f, 0.0f, true, 1.5f },
		{ GAP_DOORWAY, -1.8f, 2.5f, false, 1.4f },
		{ GAP_OPEN, 1.8f, 3.0f, false, 2.6f },
		{ GAP_OPEN, 0.0f, 7.2f, true, 2.2f },
		{ GAP_DOORWAY, 3.6f, 9.3f, false, 1.4f },
		{ GAP_DOORWAY, -1.8f, 6.1f, false, 1.3f },
		{ GAP_DOORWAY, -7.4f, 7.7f, false, 1.2f },
		{ GAP_WINDOW, -4.6f, 0.0f, true, 2.4f },
		{ GAP_WINDOW, 5.8f, -0.8f, true, 3.2f },
		{ GAP_WINDOW, 9.8f, 2.6f, false, 2.6f },
		{ GAP_WINDOW, 0.9f, 12.0f, true, 2.4f },
		{ GAP_WINDOW, 6.0f, 11.4f, true, 1.6f },
		{ GAP_WINDOW, -4.6f, 10.0f, true, 2.2f },
	}, 0.0f, 1.9f },
	// L_TRIPLE: three bedrooms
	{ {
		{ 0.0f, 0.0f, 2.2f, 12.0f, K_HALL },
		{ 2.2f, 0.0f, 9.2f, 6.0f, K_LIVING },
		{ 2.2f, 6.0f, 6.6f, 10.0f, K_KITCHEN },
		{ -4.6f, 0.0f, 0.0f, 4.0f, K_BED },
		{ -3.0f, 4.0f, 0.0f, 6.8f, K_BATH },
		{ -4.6f, 6.8f, 0.0f, 11.0f, K_BED },
		{ 2.2f, 10.0f, 7.0f, 14.0f, K_BED },
	}, {
		{ GAP_FRONT, 1.1f, 0.0f, true, 1.0f },
		{ GAP_OPEN, 2.2f, 3.0f, false, 2.0f },
		{ GAP_DOORWAY, 2.2f, 8.0f, false, 1.3f },
		{ GAP_DOORWAY, 0.0f, 2.0f, false, 1.1f },
		{ GAP_DOORWAY, 0.0f, 5.4f, false, 1.1f },
		{ GAP_DOORWAY, 0.0f, 8.9f, false, 1.1f },
		{ GAP_DOORWAY, 2.2f, 11.0f, false, 1.1f },
		{ GAP_WINDOW, 5.7f, 0.0f, true, 2.6f },
		{ GAP_WINDOW, 9.2f, 3.0f, false, 2.0f },
		{ GAP_WINDOW, 6.6f, 8.0f, false, 1.3f },
		{ GAP_WINDOW, -2.3f, 0.0f, true, 1.6f },
		{ GAP_WINDOW, -4.6f, 8.9f, false, 1.6f },
		{ GAP_WINDOW, 4.6f, 14.0f, true, 1.7f },
	}, 1.1f, 1.7f },
	// L_OPENPLAN: a loft with rooms at one end
	{ {
		{ 0.0f, 0.0f, 9.4f, 7.0f, K_LIVING_KITCHEN },
		{ 9.4f, 0.0f, 13.0f, 3.6f, K_STUDY },
		{ 9.4f, 3.6f, 14.0f, 8.6f, K_BED },
		{ 14.0f, 4.4f, 17.0f, 7.6f, K_BATH },
		{ 0.0f, 7.0f, 3.0f, 9.8f, K_STORE },
	}, {
		{ GAP_FRONT, 1.6f, 0.0f, true, 1.2f },
		{ GAP_DOORWAY, 9.4f, 1.8f, false, 1.3f },
		{ GAP_DOORWAY, 9.4f, 5.3f, false, 1.3f },
		{ GAP_DOORWAY, 14.0f, 6.0f, false, 1.1f },
		{ GAP_DOORWAY, 1.5f, 7.0f, true, 1.1f },
		{ GAP_WINDOW, 6.2f, 0.0f, true, 3.4f },
		{ GAP_WINDOW, 0.0f, 3.5f, false, 2.8f },
		{ GAP_WINDOW, 11.2f, 0.0f, true, 1.8f },
		{ GAP_WINDOW, 11.7f, 8.6f, true, 2.0f },
	}, 1.6f, 1.7f },
	// L_OFFICE_FLOOR: work: a reception, one big room, private rooms along a passage
	{ {
		{ -3.0f, 0.0f, 3.0f, 5.0f, K_RECEPTION },
		{ 3.0f, -1.0f, 12.0f, 7.0f, K_OFFICE },
		{ -8.4f, 0.0f, -3.0f, 5.0f, K_BOSS },
		{ -8.4f, 5.0f, 3.0f, 6.8f, K_HALL },
		{ -8.4f, 6.8f, -4.0f, 11.0f, K_PRIVATE },
		{ -4.0f, 6.8f, 2.0f, 12.0f, K_MEETING },
		{ 3.0f, 7.0f, 7.0f, 11.0f, K_STAFF },
		{ 7.0f, 7.0f, 10.4f, 10.0f, K_TOILETS },
	}, {
		{ GAP_FRONT, 0.0f, 0.0f, true, 1.8f },
		{ GAP_OPEN, 3.0f, 2.5f, false, 2.4f },
		{ GAP_OPEN, 0.0f, 5.0f, true, 2.0f },
		{ GAP_DOORWAY, -3.0f, 2.5f, false, 1.2f },
		{ GAP_DOORWAY, -6.2f, 6.8f, true, 1.1f },
		{ GAP_DOORWAY, -1.0f, 6.8f, true, 1.3f },
		{ GAP_DOORWAY, 5.0f, 7.0f, true, 1.1f },
		{ GAP_DOORWAY, 8.7f, 7.0f, true, 1.1f },
		{ GAP_WINDOW, 5.7f, -1.0f, true, 3.2f },
		{ GAP_WINDOW, 10.02f, -1.0f, true, 3.2f },
		{ GAP_WINDOW, 12.0f, 3.0f, false, 3.0f },
		{ GAP_WINDOW, -5.7f, 0.0f, true, 2.2f },
		{ GAP_WINDOW, -6.2f, 11.0f, true, 2.0f },
		{ GAP_WINDOW, -1.0f, 12.0f, true, 2.6f },
	}, 0.0f, 1.7f },
	// L_OFFICE_LONG: work: desks in a long room, the boss at the end
	{ {
		{ 0.0f, 0.0f, 6.0f, 4.4f, K_RECEPTION },
		{ 0.0f, 4.4f, 8.6f, 15.0f, K_OFFICE },
		{ -4.4f, 4.4f, 0.0f, 8.4f, K_PRIVATE },
		{ -4.4f, 8.4f, 0.0f, 12.4f, K_PRIVATE },
		{ 0.0f, 15.0f, 5.4f, 20.0f, K_BOSS },
		{ -5.4f, 0.0f, 0.0f, 4.4f, K_MEETING },
		{ 6.0f, 1.2f, 9.0f, 4.4f, K_TOILETS },
		{ 5.4f, 15.0f, 9.6f, 18.8f, K_STAFF },
	}, {
		{ GAP_FRONT, 1.4f, 0.0f, true, 1.8f },
		{ GAP_OPEN, 3.0f, 4.4f, true, 2.2f },
		{ GAP_DOORWAY, 0.0f, 6.4f, false, 1.1f },
		{ GAP_DOORWAY, 0.0f, 10.4f, false, 1.1f },
		{ GAP_DOORWAY, 2.7f, 15.0f, true, 1.2f },
		{ GAP_DOORWAY, 0.0f, 2.2f, false, 1.2f },
		{ GAP_DOORWAY, 7.3f, 4.4f, true, 1.1f },
		{ GAP_DOORWAY, 7.0f, 15.0f, true, 1.1f },
		{ GAP_WINDOW, 4.32f, 0.0f, true, 2.2f },
		{ GAP_WINDOW, -2.7f, 0.0f, true, 2.6f },
		{ GAP_WINDOW, 8.6f, 7.05f, false, 3.2f },
		{ GAP_WINDOW, 8.6f, 12.35f, false, 3.2f },
		{ GAP_WINDOW, -4.4f, 6.4f, false, 1.8f },
		{ GAP_WINDOW, -4.4f, 10.4f, false, 1.8f },
		{ GAP_WINDOW, 2.7f, 20.0f, true, 2.6f },
	}, 1.4f, 1.7f },
	// L_OFFICE_SMALL: work: one room for all, one for the boss
	{ {
		{ 0.0f, 0.0f, 8.0f, 6.4f, K_OFFICE },
		{ 8.0f, 0.0f, 12.8f, 5.0f, K_BOSS },
		{ 8.0f, 5.0f, 11.6f, 8.4f, K_ARCHIVE },
		{ 0.0f, 6.4f, 2.8f, 9.2f, K_TOILETS },
		{ 2.8f, 6.4f, 7.2f, 10.0f, K_STAFF },
	}, {
		{ GAP_FRONT, 1.3f, 0.0f, true, 1.6f },
		{ GAP_DOORWAY, 8.0f, 2.5f, false, 1.2f },
		{ GAP_DOORWAY, 8.0f, 5.7f, false, 1.0f },
		{ GAP_DOORWAY, 1.4f, 6.4f, true, 1.0f },
		{ GAP_DOORWAY, 5.0f, 6.4f, true, 1.2f },
		{ GAP_WINDOW, 5.6f, 0.0f, true, 3.4f },
		{ GAP_WINDOW, 10.4f, 0.0f, true, 2.4f },
		{ GAP_WINDOW, 0.0f, 3.2f, false, 2.4f },
		{ GAP_WINDOW, 5.0f, 10.0f, true, 1.8f },
	}, 1.3f, 1.7f },
	// L_OFFICE_TRADING: work: one great floor behind glass
	{ {
		{ -3.0f, 0.0f, 3.0f, 4.0f, K_RECEPTION },
		{ -9.0f, 4.0f, 9.0f, 13.4f, K_OFFICE },
		{ 3.0f, -1.4f, 9.0f, 4.0f, K_MEETING },
		{ -9.0f, -1.4f, -3.0f, 4.0f, K_BOSS },
		{ 9.0f, 4.0f, 13.6f, 8.4f, K_PRIVATE },
		{ 9.0f, 8.4f, 12.2f, 11.4f, K_TOILETS },
		{ -13.4f, 4.6f, -9.0f, 9.0f, K_STAFF },
		{ -13.0f, 9.0f, -9.0f, 12.6f, K_ARCHIVE },
	}, {
		{ GAP_FRONT, 0.0f, 0.0f, true, 2.0f },
		{ GAP_OPEN, 0.0f, 4.0f, true, 2.8f },
		{ GAP_DOORWAY, 7.2f, 4.0f, true, 1.4f },
		{ GAP_DOORWAY, -7.2f, 4.0f, true, 1.4f },
		{ GAP_DOORWAY, 9.0f, 6.2f, false, 1.1f },
		{ GAP_DOORWAY, 9.0f, 9.9f, false, 1.1f },
		{ GAP_DOORWAY, -9.0f, 6.8f, false, 1.1f },
		{ GAP_DOORWAY, -9.0f, 10.8f, false, 1.1f },
		{ GAP_WINDOW, -5.4f, 13.4f, true, 4.0f },
		{ GAP_WINDOW, 0.0f, 13.4f, true, 4.0f },
		{ GAP_WINDOW, 5.4f, 13.4f, true, 4.0f },
		{ GAP_WINDOW, 6.0f, -1.4f, true, 3.0f },
		{ GAP_WINDOW, -6.0f, -1.4f, true, 3.0f },
		{ GAP_WINDOW, 13.6f, 6.2f, false, 2.2f },
	}, 0.0f, 1.9f },
	// L_OFFICE_PARTNERS: work: a passage with doors to both sides
	{ {
		{ -3.6f, 0.0f, 3.6f, 5.0f, K_RECEPTION },
		{ -1.0f, 5.0f, 1.0f, 17.0f, K_HALL },
		{ -5.6f, 5.0f, -1.0f, 9.2f, K_PRIVATE },
		{ 1.0f, 5.0f, 5.6f, 9.2f, K_PRIVATE },
		{ -5.6f, 9.2f, -1.0f, 13.4f, K_PRIVATE },
		{ 1.0f, 9.2f, 6.6f, 14.4f, K_MEETING },
		{ -3.6f, 17.0f, 3.6f, 22.0f, K_BOSS },
		{ -4.8f, 13.4f, -1.0f, 17.0f, K_ARCHIVE },
		{ 1.0f, 14.4f, 4.0f, 17.0f, K_TOILETS },
	}, {
		{ GAP_FRONT, 0.0f, 0.0f, true, 1.8f },
		{ GAP_OPEN, 0.0f, 5.0f, true, 1.7f },
		{ GAP_DOORWAY, -1.0f, 7.1f, false, 1.1f },
		{ GAP_DOORWAY, 1.0f, 7.1f, false, 1.1f },
		{ GAP_DOORWAY, -1.0f, 11.3f, false, 1.1f },
		{ GAP_DOORWAY, 1.0f, 11.8f, false, 1.3f },
		{ GAP_DOORWAY, 0.0f, 17.0f, true, 1.3f },
		{ GAP_DOORWAY, -1.0f, 15.2f, false, 1.1f },
		{ GAP_DOORWAY, 1.0f, 15.7f, false, 1.1f },
		{ GAP_WINDOW, -2.4f, 0.0f, true, 1.9f },
		{ GAP_WINDOW, -5.6f, 7.1f, false, 1.8f },
		{ GAP_WINDOW, 5.6f, 7.1f, false, 1.8f },
		{ GAP_WINDOW, -5.6f, 11.3f, false, 1.8f },
		{ GAP_WINDOW, 6.6f, 11.8f, false, 2.6f },
		{ GAP_WINDOW, 0.0f, 22.0f, true, 3.0f },
	}, 0.0f, 1.9f },
	// L_OFFICE_CORNER: work: a waiting room and three desks
	{ {
		{ -4.0f, 0.0f, 2.0f, 4.6f, K_RECEPTION },
		{ 2.0f, -0.6f, 8.4f, 6.2f, K_OFFICE },
		{ -4.0f, 4.6f, 0.4f, 8.8f, K_PRIVATE },
		{ 0.4f, 6.2f, 3.2f, 9.0f, K_TOILETS },
		{ 3.2f, 6.2f, 7.6f, 9.8f, K_STAFF },
		{ -7.4f, 0.4f, -4.0f, 4.6f, K_ARCHIVE },
	}, {
		{ GAP_FRONT, -1.4f, 0.0f, true, 1.6f },
		{ GAP_OPEN, 2.0f, 2.3f, false, 2.2f },
		{ GAP_DOORWAY, -1.8f, 4.6f, true, 1.1f },
		{ GAP_DOORWAY, 2.6f, 6.2f, true, 1.0f },
		{ GAP_DOORWAY, 5.4f, 6.2f, true, 1.2f },
		{ GAP_DOORWAY, -4.0f, 2.5f, false, 1.1f },
		{ GAP_WINDOW, 0.8f, 0.0f, true, 1.9f },
		{ GAP_WINDOW, 5.2f, -0.6f, true, 3.4f },
		{ GAP_WINDOW, 8.4f, 2.8f, false, 2.6f },
		{ GAP_WINDOW, -4.0f, 6.7f, false, 1.8f },
		{ GAP_WINDOW, 5.4f, 9.8f, true, 1.8f },
	}, -1.4f, 1.7f },
	// L_DEPOT_HALL: work: one hall of racks, the office at the side
	{ {
		{ 0.0f, 0.0f, 14.0f, 18.0f, K_DEPOT },
		{ 14.0f, 0.0f, 18.4f, 4.6f, K_PRIVATE },
		{ 14.0f, 4.6f, 17.0f, 7.4f, K_TOILETS },
		{ 14.0f, 7.4f, 18.4f, 11.4f, K_STAFF },
	}, {
		{ GAP_FRONT, 3.0f, 0.0f, true, 2.2f },
		{ GAP_DOORWAY, 14.0f, 2.3f, false, 1.2f },
		{ GAP_DOORWAY, 14.0f, 6.0f, false, 1.1f },
		{ GAP_DOORWAY, 14.0f, 9.4f, false, 1.2f },
		{ GAP_WINDOW, 16.2f, 0.0f, true, 1.8f },
		{ GAP_WINDOW, 0.0f, 5.4f, false, 3.0f },
		{ GAP_WINDOW, 0.0f, 12.6f, false, 3.0f },
		{ GAP_WINDOW, 4.2f, 18.0f, true, 3.0f },
		{ GAP_WINDOW, 9.8f, 18.0f, true, 3.0f },
		{ GAP_WINDOW, 18.4f, 9.4f, false, 1.6f },
	}, 3.0f, 1.7f },
	// L_DEPOT_WIDE: work: wide in front, more behind
	{ {
		{ -11.0f, 0.0f, 9.0f, 11.0f, K_DEPOT },
		{ 9.0f, 0.0f, 13.4f, 4.0f, K_PRIVATE },
		{ 9.0f, 4.0f, 13.4f, 8.0f, K_STAFF },
		{ 9.0f, 8.0f, 12.0f, 10.8f, K_TOILETS },
		{ -8.0f, 11.0f, 5.0f, 20.0f, K_DEPOT },
	}, {
		{ GAP_FRONT, -1.0f, 0.0f, true, 2.2f },
		{ GAP_DOORWAY, 9.0f, 2.0f, false, 1.2f },
		{ GAP_DOORWAY, 9.0f, 6.0f, false, 1.2f },
		{ GAP_DOORWAY, 9.0f, 9.4f, false, 1.1f },
		{ GAP_OPEN, -1.5f, 11.0f, true, 4.4f },
		{ GAP_WINDOW, 11.2f, 0.0f, true, 1.8f },
		{ GAP_WINDOW, -7.0f, 0.0f, true, 3.0f },
		{ GAP_WINDOW, 5.4f, 0.0f, true, 3.0f },
		{ GAP_WINDOW, -11.0f, 5.5f, false, 3.0f },
		{ GAP_WINDOW, -8.0f, 15.5f, false, 3.0f },
		{ GAP_WINDOW, -1.5f, 20.0f, true, 3.0f },
	}, -1.0f, 1.7f },
	// L_DEPOT_TWIN: work: two halls, one step aside
	{ {
		{ 0.0f, 0.0f, 10.0f, 10.0f, K_DEPOT },
		{ 10.0f, 2.0f, 20.0f, 13.0f, K_DEPOT },
		{ 0.0f, 10.0f, 4.8f, 14.2f, K_PRIVATE },
		{ 4.8f, 10.0f, 7.6f, 12.8f, K_TOILETS },
	}, {
		{ GAP_FRONT, 2.6f, 0.0f, true, 2.2f },
		{ GAP_OPEN, 10.0f, 6.0f, false, 4.4f },
		{ GAP_DOORWAY, 2.4f, 10.0f, true, 1.2f },
		{ GAP_DOORWAY, 6.2f, 10.0f, true, 1.1f },
		{ GAP_WINDOW, 7.5f, 0.0f, true, 3.0f },
		{ GAP_WINDOW, 15.0f, 2.0f, true, 3.0f },
		{ GAP_WINDOW, 20.0f, 7.5f, false, 3.0f },
		{ GAP_WINDOW, 15.0f, 13.0f, true, 3.0f },
		{ GAP_WINDOW, 0.0f, 12.1f, false, 1.6f },
		{ GAP_WINDOW, 2.4f, 14.2f, true, 1.8f },
	}, 2.6f, 1.7f },
	// L_FACTORY: work: the machines, stock and a window to watch them from
	{ {
		{ 0.0f, 0.0f, 13.0f, 14.0f, K_WORKS },
		{ 13.0f, 0.0f, 18.0f, 6.0f, K_STOCK },
		{ 13.0f, 6.0f, 17.6f, 10.4f, K_PRIVATE },
		{ -4.8f, 1.0f, 0.0f, 5.6f, K_STAFF },
		{ -3.2f, 5.6f, 0.0f, 8.6f, K_TOILETS },
	}, {
		{ GAP_FRONT, 2.4f, 0.0f, true, 2.0f },
		{ GAP_OPEN, 13.0f, 3.0f, false, 2.6f },
		{ GAP_DOORWAY, 13.0f, 8.2f, false, 1.2f },
		{ GAP_DOORWAY, 0.0f, 3.3f, false, 1.2f },
		{ GAP_DOORWAY, 0.0f, 7.1f, false, 1.1f },
		{ GAP_WINDOW, 7.8f, 0.0f, true, 3.0f },
		{ GAP_WINDOW, 0.0f, 11.48f, false, 3.0f },
		{ GAP_WINDOW, 3.9f, 14.0f, true, 3.0f },
		{ GAP_WINDOW, 9.1f, 14.0f, true, 3.0f },
		{ GAP_WINDOW, 17.6f, 8.2f, false, 1.8f },
		{ GAP_WINDOW, -4.8f, 3.3f, false, 1.6f },
	}, 2.4f, 1.7f },
	// L_WORKSHOP: work: one shed
	{ {
		{ 0.0f, 0.0f, 9.0f, 10.0f, K_WORKS },
		{ 0.0f, 10.0f, 5.0f, 14.0f, K_STOCK },
		{ 5.0f, 10.0f, 9.4f, 13.8f, K_PRIVATE },
		{ 9.0f, 1.0f, 12.0f, 4.0f, K_TOILETS },
	}, {
		{ GAP_FRONT, 2.2f, 0.0f, true, 2.0f },
		{ GAP_OPEN, 2.5f, 10.0f, true, 2.2f },
		{ GAP_DOORWAY, 7.0f, 10.0f, true, 1.1f },
		{ GAP_DOORWAY, 9.0f, 2.5f, false, 1.1f },
		{ GAP_WINDOW, 6.75f, 0.0f, true, 2.6f },
		{ GAP_WINDOW, 0.0f, 5.0f, false, 2.8f },
		{ GAP_WINDOW, 9.0f, 7.0f, false, 2.6f },
		{ GAP_WINDOW, 7.2f, 13.8f, true, 1.8f },
	}, 2.2f, 1.7f },
	// L_SHOP_WIDE: work: windows to both sides of the door
	{ {
		{ -6.4f, 0.0f, 6.4f, 8.0f, K_SHOP },
		{ -6.4f, 8.0f, -0.8f, 12.2f, K_STOCK },
		{ -0.8f, 8.0f, 3.4f, 11.8f, K_PRIVATE },
		{ 3.4f, 8.0f, 6.4f, 10.8f, K_TOILETS },
	}, {
		{ GAP_FRONT, 0.0f, 0.0f, true, 1.8f },
		{ GAP_DOORWAY, -3.6f, 8.0f, true, 1.2f },
		{ GAP_DOORWAY, 1.3f, 8.0f, true, 1.1f },
		{ GAP_DOORWAY, 4.9f, 8.0f, true, 1.1f },
		{ GAP_WINDOW, -4.1f, 0.0f, true, 3.8f },
		{ GAP_WINDOW, 4.1f, 0.0f, true, 3.8f },
	}, 0.0f, 1.7f },
	// L_SHOP_DEEP: work: narrow and long
	{ {
		{ 0.0f, 0.0f, 7.0f, 13.0f, K_SHOP },
		{ 0.0f, 13.0f, 4.0f, 17.0f, K_STOCK },
		{ 4.0f, 13.0f, 7.0f, 15.8f, K_TOILETS },
	}, {
		{ GAP_FRONT, 1.5f, 0.0f, true, 1.6f },
		{ GAP_DOORWAY, 2.0f, 13.0f, true, 1.2f },
		{ GAP_DOORWAY, 5.5f, 13.0f, true, 1.1f },
		{ GAP_WINDOW, 5.04f, 0.0f, true, 3.2f },
	}, 1.5f, 1.7f },
	// L_SHOP_DOUBLE: work: two rooms side by side
	{ {
		{ 0.0f, 0.0f, 8.0f, 7.4f, K_SHOP },
		{ 8.0f, 1.0f, 14.6f, 7.4f, K_SHOP },
		{ 0.0f, 7.4f, 5.0f, 11.4f, K_STOCK },
		{ 5.0f, 7.4f, 8.0f, 10.2f, K_TOILETS },
	}, {
		{ GAP_FRONT, 1.6f, 0.0f, true, 1.8f },
		{ GAP_OPEN, 8.0f, 4.2f, false, 3.2f },
		{ GAP_DOORWAY, 2.5f, 7.4f, true, 1.2f },
		{ GAP_DOORWAY, 6.5f, 7.4f, true, 1.1f },
		{ GAP_WINDOW, 5.6f, 0.0f, true, 3.8f },
		{ GAP_WINDOW, 11.3f, 1.0f, true, 3.8f },
		{ GAP_WINDOW, 14.6f, 4.2f, false, 2.6f },
	}, 1.6f, 1.7f },
	// L_SHOP_SMALL: work: one room and a store
	{ {
		{ 0.0f, 0.0f, 6.4f, 6.8f, K_SHOP },
		{ 0.0f, 6.8f, 3.6f, 10.0f, K_STOCK },
		{ 3.6f, 6.8f, 6.4f, 9.4f, K_TOILETS },
	}, {
		{ GAP_FRONT, 1.4f, 0.0f, true, 1.4f },
		{ GAP_DOORWAY, 1.8f, 6.8f, true, 1.1f },
		{ GAP_DOORWAY, 5.0f, 6.8f, true, 1.0f },
		{ GAP_WINDOW, 4.48f, 0.0f, true, 2.8f },
	}, 1.4f, 1.7f },
	// L_CAFE_CORNER: work: tables, the kitchen beside them
	{ {
		{ 0.0f, 0.0f, 9.4f, 8.0f, K_TABLES },
		{ 9.4f, 1.4f, 13.8f, 6.4f, K_GALLEY },
		{ 0.0f, 8.0f, 3.0f, 10.8f, K_TOILETS },
		{ 9.4f, 6.4f, 13.4f, 10.0f, K_STOCK },
	}, {
		{ GAP_FRONT, 1.6f, 0.0f, true, 1.6f },
		{ GAP_DOORWAY, 9.4f, 3.9f, false, 1.3f },
		{ GAP_DOORWAY, 1.5f, 8.0f, true, 1.1f },
		{ GAP_DOORWAY, 11.4f, 6.4f, true, 1.1f },
		{ GAP_WINDOW, 6.77f, 0.0f, true, 4.0f },
		{ GAP_WINDOW, 0.0f, 4.0f, false, 3.0f },
		{ GAP_WINDOW, 6.58f, 8.0f, true, 2.6f },
	}, 1.6f, 1.7f },
	// L_CAFE_WIDE: work: a long room along the street
	{ {
		{ -8.0f, 0.0f, 6.0f, 6.6f, K_TABLES },
		{ -3.0f, 6.6f, 3.4f, 11.0f, K_GALLEY },
		{ 3.4f, 6.6f, 6.0f, 9.8f, K_TOILETS },
		{ -7.0f, 6.6f, -3.0f, 10.2f, K_STOCK },
	}, {
		{ GAP_FRONT, 0.0f, 0.0f, true, 1.8f },
		{ GAP_DOORWAY, 0.2f, 6.6f, true, 1.3f },
		{ GAP_DOORWAY, 4.7f, 6.6f, true, 1.1f },
		{ GAP_DOORWAY, -3.0f, 8.4f, false, 1.1f },
		{ GAP_WINDOW, -4.92f, 0.0f, true, 4.0f },
		{ GAP_WINDOW, 3.48f, 0.0f, true, 3.6f },
		{ GAP_WINDOW, -8.0f, 3.3f, false, 2.8f },
		{ GAP_WINDOW, 6.0f, 3.3f, false, 2.6f },
	}, 0.0f, 1.7f },
	// L_TWIN: two rooms side by side
	{ {
		{ 0.0f, 0.0f, 4.4f, 4.6f, K_LIVING },
		{ 4.4f, 0.0f, 7.6f, 3.6f, K_KITCHEN },
		{ 0.0f, 4.6f, 4.4f, 8.2f, K_BED },
		{ 4.4f, 3.6f, 7.0f, 6.2f, K_BATH },
	}, {
		{ GAP_FRONT, 1.0f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 4.4f, 1.8f, false, 1.1f },
		{ GAP_DOORWAY, 2.2f, 4.6f, true, 1.1f },
		{ GAP_DOORWAY, 5.7f, 3.6f, true, 1.1f },
		{ GAP_WINDOW, 3.3f, 0.0f, true, 1.5f },
		{ GAP_WINDOW, 6.0f, 0.0f, true, 1.2f },
		{ GAP_WINDOW, 2.2f, 8.2f, true, 1.4f },
	}, 1.0f, 1.7f },
	// L_SNUG: one room, the kitchen beside it
	{ {
		{ 0.0f, 0.0f, 6.6f, 5.8f, K_STUDIO },
		{ 6.6f, 0.8f, 9.4f, 3.8f, K_KITCHEN },
		{ 0.0f, 5.8f, 2.6f, 8.4f, K_BATH },
		{ 2.6f, 5.8f, 5.2f, 8.0f, K_STORE },
	}, {
		{ GAP_FRONT, 1.2f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 6.6f, 2.3f, false, 1.1f },
		{ GAP_DOORWAY, 1.3f, 5.8f, true, 1.1f },
		{ GAP_DOORWAY, 3.9f, 5.8f, true, 1.0f },
		{ GAP_WINDOW, 4.62f, 0.0f, true, 1.7f },
		{ GAP_WINDOW, 9.4f, 2.3f, false, 1.1f },
		{ GAP_WINDOW, 0.0f, 2.9f, false, 1.3f },
	}, 1.2f, 1.7f },
	// L_PIER: a long living room, the rest beside it
	{ {
		{ 0.0f, 0.0f, 5.0f, 8.0f, K_LIVING },
		{ 5.0f, 1.0f, 8.2f, 4.4f, K_KITCHEN },
		{ 5.0f, 4.4f, 9.0f, 8.2f, K_BED },
		{ 0.0f, 8.0f, 2.6f, 10.6f, K_BATH },
	}, {
		{ GAP_FRONT, 1.1f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 5.0f, 2.7f, false, 1.2f },
		{ GAP_DOORWAY, 5.0f, 6.2f, false, 1.1f },
		{ GAP_DOORWAY, 1.3f, 8.0f, true, 1.1f },
		{ GAP_WINDOW, 3.4f, 0.0f, true, 1.8f },
		{ GAP_WINDOW, 0.0f, 2.4f, false, 2.0f },
		{ GAP_WINDOW, 8.2f, 2.7f, false, 1.2f },
		{ GAP_WINDOW, 7.0f, 8.2f, true, 1.5f },
	}, 1.1f, 1.7f },
	// L_HOOK: round the corner to the bedrooms
	{ {
		{ 0.0f, 0.0f, 5.2f, 5.0f, K_LIVING_KITCHEN },
		{ 5.2f, 3.2f, 6.6f, 8.8f, K_HALL },
		{ 0.0f, 5.0f, 5.2f, 8.8f, K_BED },
		{ 6.6f, 3.2f, 9.0f, 5.8f, K_BATH },
		{ 6.6f, 5.8f, 10.2f, 9.4f, K_BED },
	}, {
		{ GAP_FRONT, 1.2f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 5.2f, 4.1f, false, 1.1f },
		{ GAP_DOORWAY, 5.2f, 6.9f, false, 1.1f },
		{ GAP_DOORWAY, 6.6f, 4.5f, false, 1.1f },
		{ GAP_DOORWAY, 6.6f, 7.3f, false, 1.1f },
		{ GAP_WINDOW, 3.74f, 0.0f, true, 1.6f },
		{ GAP_WINDOW, 0.0f, 2.5f, false, 1.3f },
		{ GAP_WINDOW, 0.0f, 6.9f, false, 1.4f },
		{ GAP_WINDOW, 10.2f, 7.6f, false, 1.4f },
	}, 1.2f, 1.7f },
	// L_STEPS: the table in an alcove
	{ {
		{ 0.0f, 0.0f, 5.0f, 4.4f, K_LIVING },
		{ -3.4f, 1.0f, 0.0f, 4.4f, K_DINING },
		{ -3.4f, 4.4f, 0.0f, 7.4f, K_KITCHEN },
		{ 0.0f, 4.4f, 4.0f, 8.2f, K_BED },
		{ 4.0f, 4.4f, 6.6f, 7.0f, K_BATH },
	}, {
		{ GAP_FRONT, 3.8f, 0.0f, true, 1.0f },
		{ GAP_OPEN, 0.0f, 2.7f, false, 1.8f },
		{ GAP_DOORWAY, -1.7f, 4.4f, true, 1.2f },
		{ GAP_DOORWAY, 2.0f, 4.4f, true, 1.1f },
		{ GAP_DOORWAY, 4.0f, 5.7f, false, 1.1f },
		{ GAP_WINDOW, 1.5f, 0.0f, true, 1.7f },
		{ GAP_WINDOW, -3.4f, 2.7f, false, 1.4f },
		{ GAP_WINDOW, -3.4f, 5.9f, false, 1.1f },
		{ GAP_WINDOW, 2.0f, 8.2f, true, 1.4f },
	}, 3.8f, 1.7f },
	// L_TANDEM: one bedroom to the street, one at the back
	{ {
		{ 0.0f, 0.0f, 4.2f, 5.0f, K_LIVING },
		{ 4.2f, 0.0f, 7.8f, 3.8f, K_BED },
		{ 0.0f, 5.0f, 4.2f, 8.0f, K_KITCHEN },
		{ 4.2f, 5.0f, 6.8f, 7.6f, K_BATH },
		{ 0.0f, 8.0f, 4.2f, 11.8f, K_BED },
	}, {
		{ GAP_FRONT, 1.0f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 4.2f, 1.9f, false, 1.1f },
		{ GAP_DOORWAY, 2.1f, 5.0f, true, 1.3f },
		{ GAP_DOORWAY, 4.2f, 6.3f, false, 1.1f },
		{ GAP_DOORWAY, 2.1f, 8.0f, true, 1.1f },
		{ GAP_WINDOW, 3.15f, 0.0f, true, 1.4f },
		{ GAP_WINDOW, 0.0f, 2.5f, false, 1.4f },
		{ GAP_WINDOW, 6.0f, 0.0f, true, 1.4f },
		{ GAP_WINDOW, 2.1f, 11.8f, true, 1.5f },
	}, 1.0f, 1.7f },
	// L_QUAD: four rooms off one hall
	{ {
		{ -1.0f, 0.0f, 1.0f, 7.2f, K_HALL },
		{ 1.0f, 0.0f, 6.0f, 4.6f, K_LIVING },
		{ -4.8f, 0.0f, -1.0f, 4.0f, K_BED },
		{ -3.4f, 4.0f, -1.0f, 6.6f, K_BATH },
		{ 1.0f, 4.6f, 4.6f, 7.8f, K_KITCHEN },
	}, {
		{ GAP_FRONT, 0.0f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 1.0f, 2.3f, false, 1.4f },
		{ GAP_DOORWAY, -1.0f, 2.0f, false, 1.1f },
		{ GAP_DOORWAY, -1.0f, 5.3f, false, 1.1f },
		{ GAP_DOORWAY, 1.0f, 5.9f, false, 1.1f },
		{ GAP_WINDOW, 3.5f, 0.0f, true, 1.9f },
		{ GAP_WINDOW, 6.0f, 2.3f, false, 1.5f },
		{ GAP_WINDOW, -2.9f, 0.0f, true, 1.5f },
		{ GAP_WINDOW, 4.6f, 6.2f, false, 1.2f },
	}, 0.0f, 1.7f },
	// L_ELL: the living room beside the hall
	{ {
		{ 0.0f, 0.0f, 1.7f, 6.0f, K_HALL },
		{ 1.7f, 0.0f, 7.0f, 5.0f, K_LIVING_KITCHEN },
		{ -3.8f, 0.0f, 0.0f, 3.8f, K_BED },
		{ -2.6f, 3.8f, 0.0f, 6.4f, K_BATH },
		{ 0.0f, 6.0f, 4.2f, 9.8f, K_BED },
	}, {
		{ GAP_FRONT, 0.85f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 1.7f, 2.5f, false, 1.2f },
		{ GAP_DOORWAY, 0.0f, 1.9f, false, 1.1f },
		{ GAP_DOORWAY, 0.0f, 4.9f, false, 1.1f },
		{ GAP_DOORWAY, 0.85f, 6.0f, true, 1.1f },
		{ GAP_WINDOW, 4.88f, 0.0f, true, 1.9f },
		{ GAP_WINDOW, 7.0f, 2.5f, false, 1.5f },
		{ GAP_WINDOW, -1.9f, 0.0f, true, 1.4f },
		{ GAP_WINDOW, 2.1f, 9.8f, true, 1.5f },
	}, 0.85f, 1.7f },
	// L_ENFILADE: a small hall, then one room after the other
	{ {
		{ 0.0f, 0.0f, 1.8f, 3.0f, K_HALL },
		{ 1.8f, 0.0f, 7.0f, 4.8f, K_LIVING },
		{ -2.6f, 0.2f, 0.0f, 2.8f, K_BATH },
		{ 1.8f, 4.8f, 5.0f, 8.0f, K_KITCHEN },
		{ 5.0f, 4.8f, 9.0f, 8.8f, K_BED },
	}, {
		{ GAP_FRONT, 0.9f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 1.8f, 1.5f, false, 1.3f },
		{ GAP_DOORWAY, 0.0f, 1.5f, false, 1.1f },
		{ GAP_DOORWAY, 3.4f, 4.8f, true, 1.2f },
		{ GAP_DOORWAY, 6.0f, 4.8f, true, 1.1f },
		{ GAP_WINDOW, 4.4f, 0.0f, true, 2.0f },
		{ GAP_WINDOW, 7.0f, 2.4f, false, 1.5f },
		{ GAP_WINDOW, 3.4f, 8.0f, true, 1.2f },
		{ GAP_WINDOW, 7.0f, 8.8f, true, 1.6f },
	}, 0.9f, 1.7f },
	// L_BAYFRONT: a broad living room, the bedroom behind a passage
	{ {
		{ 0.0f, 0.0f, 7.0f, 4.6f, K_LIVING },
		{ 0.0f, 4.6f, 3.4f, 8.0f, K_DINING },
		{ 3.4f, 4.6f, 7.0f, 8.0f, K_KITCHEN },
		{ 7.0f, 1.4f, 8.6f, 8.0f, K_HALL },
		{ 8.6f, 0.0f, 12.4f, 4.0f, K_BED },
		{ 8.6f, 4.0f, 11.2f, 6.8f, K_BATH },
	}, {
		{ GAP_FRONT, 1.2f, 0.0f, true, 1.0f },
		{ GAP_OPEN, 1.7f, 4.6f, true, 2.0f },
		{ GAP_DOORWAY, 3.4f, 6.3f, false, 1.3f },
		{ GAP_DOORWAY, 7.0f, 3.0f, false, 1.1f },
		{ GAP_DOORWAY, 8.6f, 2.7f, false, 1.1f },
		{ GAP_DOORWAY, 8.6f, 5.4f, false, 1.1f },
		{ GAP_WINDOW, 4.62f, 0.0f, true, 3.0f },
		{ GAP_WINDOW, 0.0f, 2.3f, false, 1.6f },
		{ GAP_WINDOW, 1.7f, 8.0f, true, 1.5f },
		{ GAP_WINDOW, 5.2f, 8.0f, true, 1.3f },
		{ GAP_WINDOW, 10.5f, 0.0f, true, 1.6f },
	}, 1.2f, 1.7f },
	// L_CLOISTER: a long hall with the bedroom at its end
	{ {
		{ 0.0f, 0.0f, 2.2f, 8.0f, K_HALL },
		{ 2.2f, 0.0f, 8.0f, 5.4f, K_LIVING },
		{ 2.2f, 5.4f, 5.6f, 8.6f, K_KITCHEN },
		{ -4.2f, 0.0f, 0.0f, 4.0f, K_DINING },
		{ -2.8f, 4.0f, 0.0f, 6.8f, K_BATH },
		{ -4.0f, 8.0f, 2.2f, 12.2f, K_BED },
	}, {
		{ GAP_FRONT, 1.1f, 0.0f, true, 1.0f },
		{ GAP_OPEN, 2.2f, 2.7f, false, 2.0f },
		{ GAP_DOORWAY, 2.2f, 6.7f, false, 1.2f },
		{ GAP_DOORWAY, 0.0f, 2.0f, false, 1.4f },
		{ GAP_DOORWAY, 0.0f, 5.4f, false, 1.1f },
		{ GAP_DOORWAY, 1.1f, 8.0f, true, 1.2f },
		{ GAP_WINDOW, 5.1f, 0.0f, true, 2.4f },
		{ GAP_WINDOW, 8.0f, 2.7f, false, 1.8f },
		{ GAP_WINDOW, 5.6f, 7.0f, false, 1.2f },
		{ GAP_WINDOW, -2.1f, 0.0f, true, 1.8f },
		{ GAP_WINDOW, -0.9f, 12.2f, true, 2.0f },
		{ GAP_WINDOW, -4.0f, 10.1f, false, 1.6f },
	}, 1.1f, 1.7f },
	// L_SPIRAL: you can walk round in a circle
	{ {
		{ 0.0f, 0.0f, 2.0f, 3.6f, K_HALL },
		{ -3.4f, 0.0f, 0.0f, 3.6f, K_KITCHEN },
		{ -3.4f, 3.6f, 2.0f, 7.4f, K_DINING },
		{ 2.0f, 1.0f, 8.0f, 6.6f, K_LIVING },
		{ 2.0f, 6.6f, 6.2f, 10.6f, K_BED },
		{ -0.8f, 7.4f, 2.0f, 10.0f, K_BATH },
	}, {
		{ GAP_FRONT, 1.0f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 2.0f, 2.3f, false, 1.4f },
		{ GAP_DOORWAY, 0.0f, 1.8f, false, 1.1f },
		{ GAP_DOORWAY, -1.7f, 3.6f, true, 1.2f },
		{ GAP_DOORWAY, 2.0f, 5.1f, false, 1.3f },
		{ GAP_DOORWAY, 4.1f, 6.6f, true, 1.1f },
		{ GAP_DOORWAY, 2.0f, 8.7f, false, 1.1f },
		{ GAP_WINDOW, 5.0f, 1.0f, true, 2.4f },
		{ GAP_WINDOW, 8.0f, 3.8f, false, 1.8f },
		{ GAP_WINDOW, -1.7f, 0.0f, true, 1.2f },
		{ GAP_WINDOW, -3.4f, 5.5f, false, 1.5f },
		{ GAP_WINDOW, 4.1f, 10.6f, true, 1.6f },
	}, 1.0f, 1.7f },
	// L_GREATROOM: one broad room, a passage behind it
	{ {
		{ 0.0f, 0.0f, 9.0f, 5.2f, K_LIVING_KITCHEN },
		{ 3.6f, 5.2f, 5.4f, 10.6f, K_HALL },
		{ -0.6f, 5.2f, 3.6f, 9.4f, K_BED },
		{ 5.4f, 5.2f, 9.4f, 9.2f, K_BED },
		{ 5.4f, 9.2f, 8.0f, 11.8f, K_BATH },
		{ 1.0f, 9.4f, 3.6f, 11.6f, K_STORE },
	}, {
		{ GAP_FRONT, 1.3f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 4.5f, 5.2f, true, 1.1f },
		{ GAP_DOORWAY, 3.6f, 7.3f, false, 1.1f },
		{ GAP_DOORWAY, 5.4f, 7.2f, false, 1.1f },
		{ GAP_DOORWAY, 5.4f, 9.9f, false, 1.1f },
		{ GAP_DOORWAY, 3.6f, 10.0f, false, 1.0f },
		{ GAP_WINDOW, 5.4f, 0.0f, true, 3.2f },
		{ GAP_WINDOW, 9.0f, 2.6f, false, 1.8f },
		{ GAP_WINDOW, 0.0f, 2.6f, false, 1.8f },
		{ GAP_WINDOW, -0.6f, 7.3f, false, 1.6f },
		{ GAP_WINDOW, 9.4f, 7.2f, false, 1.6f },
	}, 1.3f, 1.7f },
	// L_MIRADOR: a study by the door, the bedroom behind it
	{ {
		{ 0.0f, 0.0f, 2.0f, 4.6f, K_HALL },
		{ 2.0f, 0.0f, 8.4f, 5.6f, K_LIVING },
		{ -4.0f, 0.0f, 0.0f, 4.0f, K_STUDY },
		{ -4.0f, 4.6f, 2.0f, 9.0f, K_BED },
		{ 2.0f, 5.6f, 5.8f, 9.0f, K_KITCHEN },
		{ -6.6f, 5.0f, -4.0f, 7.8f, K_BATH },
	}, {
		{ GAP_FRONT, 1.0f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 2.0f, 2.3f, false, 1.5f },
		{ GAP_DOORWAY, 0.0f, 2.0f, false, 1.2f },
		{ GAP_DOORWAY, 1.0f, 4.6f, true, 1.1f },
		{ GAP_DOORWAY, 3.9f, 5.6f, true, 1.3f },
		{ GAP_DOORWAY, -4.0f, 6.4f, false, 1.1f },
		{ GAP_WINDOW, 5.2f, 0.0f, true, 2.6f },
		{ GAP_WINDOW, 8.4f, 2.8f, false, 2.0f },
		{ GAP_WINDOW, -2.0f, 0.0f, true, 1.8f },
		{ GAP_WINDOW, 3.9f, 9.0f, true, 1.4f },
		{ GAP_WINDOW, -1.0f, 9.0f, true, 1.8f },
	}, 1.0f, 1.7f },
	// L_LAGOON: living and dining along the front
	{ {
		{ 0.0f, 0.0f, 7.6f, 6.0f, K_LIVING },
		{ 7.6f, 0.0f, 11.4f, 4.4f, K_DINING },
		{ 7.6f, 4.4f, 11.0f, 8.0f, K_KITCHEN },
		{ 3.0f, 6.0f, 4.8f, 12.0f, K_HALL },
		{ -1.4f, 6.0f, 3.0f, 10.2f, K_BED },
		{ 4.8f, 8.0f, 9.0f, 12.0f, K_BED },
		{ 0.4f, 10.2f, 3.0f, 12.9f, K_BATH },
	}, {
		{ GAP_FRONT, 1.4f, 0.0f, true, 1.1f },
		{ GAP_OPEN, 7.6f, 2.2f, false, 2.4f },
		{ GAP_DOORWAY, 9.3f, 4.4f, true, 1.4f },
		{ GAP_DOORWAY, 3.9f, 6.0f, true, 1.2f },
		{ GAP_DOORWAY, 3.0f, 8.1f, false, 1.1f },
		{ GAP_DOORWAY, 4.8f, 10.0f, false, 1.1f },
		{ GAP_DOORWAY, 3.0f, 11.1f, false, 1.1f },
		{ GAP_WINDOW, 5.17f, 0.0f, true, 3.2f },
		{ GAP_WINDOW, 0.0f, 3.0f, false, 2.2f },
		{ GAP_WINDOW, 9.5f, 0.0f, true, 2.0f },
		{ GAP_WINDOW, 11.0f, 6.2f, false, 1.3f },
		{ GAP_WINDOW, -1.4f, 8.1f, false, 1.6f },
		{ GAP_WINDOW, 6.9f, 12.0f, true, 1.7f },
	}, 1.4f, 1.7f },
	// L_SALON: rooms on three sides of a great one
	{ {
		{ 0.0f, 0.0f, 9.0f, 6.4f, K_LIVING },
		{ 9.0f, 0.0f, 13.0f, 4.6f, K_STUDY },
		{ 4.0f, 6.4f, 6.0f, 11.4f, K_HALL },
		{ 0.0f, 6.4f, 4.0f, 10.6f, K_BED },
		{ 6.0f, 6.4f, 10.4f, 10.8f, K_BED },
		{ 3.6f, 11.4f, 6.4f, 14.0f, K_BATH },
		{ -3.8f, 1.0f, 0.0f, 5.0f, K_KITCHEN },
	}, {
		{ GAP_FRONT, 1.5f, 0.0f, true, 1.2f },
		{ GAP_DOORWAY, 9.0f, 2.3f, false, 1.4f },
		{ GAP_DOORWAY, 5.0f, 6.4f, true, 1.3f },
		{ GAP_DOORWAY, 4.0f, 8.5f, false, 1.1f },
		{ GAP_DOORWAY, 6.0f, 8.6f, false, 1.1f },
		{ GAP_DOORWAY, 5.0f, 11.4f, true, 1.1f },
		{ GAP_DOORWAY, 0.0f, 3.0f, false, 1.3f },
		{ GAP_WINDOW, 5.58f, 0.0f, true, 3.4f },
		{ GAP_WINDOW, 11.0f, 0.0f, true, 2.0f },
		{ GAP_WINDOW, 13.0f, 2.3f, false, 1.8f },
		{ GAP_WINDOW, 0.0f, 8.5f, false, 1.6f },
		{ GAP_WINDOW, 10.4f, 8.6f, false, 1.8f },
		{ GAP_WINDOW, -3.8f, 3.0f, false, 1.4f },
	}, 1.5f, 1.7f },
	// L_POOLSIDE: all the big windows at the back
	{ {
		{ -1.5f, 0.0f, 1.5f, 4.0f, K_HALL },
		{ -1.5f, 4.0f, 7.0f, 10.0f, K_LIVING },
		{ 1.5f, 0.0f, 5.0f, 4.0f, K_KITCHEN },
		{ -5.5f, 0.0f, -1.5f, 4.0f, K_STUDY },
		{ -6.0f, 4.0f, -1.5f, 8.6f, K_BED },
		{ -6.0f, 8.6f, -3.0f, 11.4f, K_BATH },
		{ 7.0f, 4.6f, 11.0f, 9.4f, K_DINING },
	}, {
		{ GAP_FRONT, 0.0f, 0.0f, true, 1.4f },
		{ GAP_OPEN, 0.0f, 4.0f, true, 2.0f },
		{ GAP_DOORWAY, 1.5f, 2.0f, false, 1.2f },
		{ GAP_DOORWAY, -1.5f, 2.0f, false, 1.3f },
		{ GAP_DOORWAY, -1.5f, 6.3f, false, 1.2f },
		{ GAP_DOORWAY, -4.5f, 8.6f, true, 1.2f },
		{ GAP_OPEN, 7.0f, 7.0f, false, 2.6f },
		{ GAP_WINDOW, 1.05f, 10.0f, true, 3.4f },
		{ GAP_WINDOW, 5.3f, 10.0f, true, 2.6f },
		{ GAP_WINDOW, 3.25f, 0.0f, true, 1.4f },
		{ GAP_WINDOW, -3.5f, 0.0f, true, 1.8f },
		{ GAP_WINDOW, -6.0f, 6.3f, false, 1.8f },
		{ GAP_WINDOW, 9.0f, 4.6f, true, 2.0f },
		{ GAP_WINDOW, 11.0f, 7.0f, false, 2.2f },
	}, 0.0f, 1.9f },
	// L_BELVEDERE: a hall between two big rooms
	{ {
		{ 0.0f, 0.0f, 3.0f, 6.4f, K_HALL },
		{ 3.0f, -1.0f, 11.6f, 5.6f, K_LIVING },
		{ -6.0f, 0.0f, 0.0f, 5.0f, K_DINING },
		{ -6.0f, 5.0f, -2.0f, 9.4f, K_KITCHEN },
		{ 3.0f, 5.6f, 8.4f, 10.8f, K_BED },
		{ 8.4f, 5.6f, 11.6f, 8.8f, K_BATH },
		{ -2.0f, 6.4f, 3.0f, 11.0f, K_BED },
	}, {
		{ GAP_FRONT, 1.5f, 0.0f, true, 1.5f },
		{ GAP_OPEN, 3.0f, 2.8f, false, 2.8f },
		{ GAP_OPEN, 0.0f, 2.5f, false, 2.4f },
		{ GAP_DOORWAY, -4.0f, 5.0f, true, 1.4f },
		{ GAP_DOORWAY, 1.5f, 6.4f, true, 1.3f },
		{ GAP_DOORWAY, 5.7f, 5.6f, true, 1.4f },
		{ GAP_DOORWAY, 8.4f, 7.2f, false, 1.2f },
		{ GAP_WINDOW, 7.3f, -1.0f, true, 3.4f },
		{ GAP_WINDOW, 11.6f, 2.3f, false, 2.6f },
		{ GAP_WINDOW, -3.0f, 0.0f, true, 2.4f },
		{ GAP_WINDOW, -6.0f, 7.2f, false, 1.6f },
		{ GAP_WINDOW, 5.7f, 10.8f, true, 2.2f },
		{ GAP_WINDOW, 0.5f, 11.0f, true, 2.0f },
	}, 1.5f, 1.9f },
	// L_OFFICE_TWIN: work: a reception between two big rooms
	{ {
		{ -2.6f, 0.0f, 2.6f, 4.6f, K_RECEPTION },
		{ 2.6f, 0.0f, 9.6f, 8.0f, K_OFFICE },
		{ -9.6f, 0.0f, -2.6f, 8.0f, K_OFFICE },
		{ -2.6f, 4.6f, 2.6f, 9.0f, K_MEETING },
		{ -2.6f, 9.0f, 0.2f, 11.8f, K_TOILETS },
		{ 0.2f, 9.0f, 4.6f, 12.4f, K_STAFF },
	}, {
		{ GAP_FRONT, 0.0f, 0.0f, true, 1.8f },
		{ GAP_OPEN, 2.6f, 2.3f, false, 2.2f },
		{ GAP_OPEN, -2.6f, 2.3f, false, 2.2f },
		{ GAP_DOORWAY, 0.0f, 4.6f, true, 1.3f },
		{ GAP_DOORWAY, -1.2f, 9.0f, true, 1.1f },
		{ GAP_DOORWAY, 1.4f, 9.0f, true, 1.1f },
		{ GAP_WINDOW, 6.1f, 0.0f, true, 3.4f },
		{ GAP_WINDOW, 9.6f, 4.0f, false, 3.0f },
		{ GAP_WINDOW, -6.1f, 0.0f, true, 3.4f },
		{ GAP_WINDOW, -9.6f, 4.0f, false, 3.0f },
		{ GAP_WINDOW, 6.1f, 8.0f, true, 2.2f },
		{ GAP_WINDOW, -6.1f, 8.0f, true, 2.2f },
	}, 0.0f, 1.7f },
	// L_OFFICE_STUDIO: work: one broad room, four doors
	{ {
		{ 0.0f, 0.0f, 10.0f, 7.0f, K_OFFICE },
		{ 10.0f, 0.0f, 14.4f, 5.0f, K_MEETING },
		{ 0.0f, 7.0f, 4.0f, 10.4f, K_STAFF },
		{ 4.0f, 7.0f, 6.8f, 9.8f, K_TOILETS },
		{ 6.8f, 7.0f, 10.8f, 11.0f, K_PRIVATE },
	}, {
		{ GAP_FRONT, 1.6f, 0.0f, true, 1.8f },
		{ GAP_DOORWAY, 10.0f, 2.5f, false, 1.3f },
		{ GAP_DOORWAY, 2.0f, 7.0f, true, 1.1f },
		{ GAP_DOORWAY, 5.4f, 7.0f, true, 1.1f },
		{ GAP_DOORWAY, 8.4f, 7.0f, true, 1.1f },
		{ GAP_WINDOW, 6.6f, 0.0f, true, 3.6f },
		{ GAP_WINDOW, 0.0f, 3.5f, false, 2.8f },
		{ GAP_WINDOW, 12.2f, 0.0f, true, 2.4f },
		{ GAP_WINDOW, 14.4f, 2.5f, false, 2.2f },
		{ GAP_WINDOW, 8.8f, 11.0f, true, 1.8f },
	}, 1.6f, 1.7f },
	// L_OFFICE_PASSAGE: work: small rooms first, the big one at the end
	{ {
		{ 0.0f, 0.0f, 5.6f, 4.6f, K_RECEPTION },
		{ 1.8f, 4.6f, 3.6f, 15.0f, K_HALL },
		{ -2.4f, 4.6f, 1.8f, 8.6f, K_PRIVATE },
		{ 3.6f, 4.6f, 8.0f, 8.6f, K_PRIVATE },
		{ 3.6f, 8.6f, 10.2f, 15.0f, K_OFFICE },
		{ -3.4f, 8.6f, 1.8f, 13.0f, K_MEETING },
		{ -1.0f, 13.0f, 1.8f, 16.0f, K_TOILETS },
		{ 5.6f, 0.6f, 9.0f, 4.6f, K_ARCHIVE },
	}, {
		{ GAP_FRONT, 1.4f, 0.0f, true, 1.7f },
		{ GAP_OPEN, 2.7f, 4.6f, true, 1.5f },
		{ GAP_DOORWAY, 1.8f, 6.6f, false, 1.1f },
		{ GAP_DOORWAY, 3.6f, 6.6f, false, 1.1f },
		{ GAP_DOORWAY, 3.6f, 11.8f, false, 1.4f },
		{ GAP_DOORWAY, 1.8f, 10.8f, false, 1.2f },
		{ GAP_DOORWAY, 1.8f, 14.0f, false, 1.1f },
		{ GAP_DOORWAY, 5.6f, 2.6f, false, 1.0f },
		{ GAP_WINDOW, 4.4f, 0.0f, true, 1.9f },
		{ GAP_WINDOW, -2.4f, 6.6f, false, 1.8f },
		{ GAP_WINDOW, 8.0f, 6.6f, false, 1.8f },
		{ GAP_WINDOW, 10.2f, 11.8f, false, 3.0f },
		{ GAP_WINDOW, 6.9f, 15.0f, true, 2.6f },
		{ GAP_WINDOW, -3.4f, 10.8f, false, 2.4f },
	}, 1.4f, 1.7f },
	// L_OFFICE_DECK: work: one great room with glass at the back
	{ {
		{ -2.0f, 0.0f, 4.0f, 4.4f, K_RECEPTION },
		{ -2.0f, 4.4f, 10.0f, 12.0f, K_OFFICE },
		{ 4.0f, -0.4f, 9.0f, 4.4f, K_BOSS },
		{ -6.4f, 4.4f, -2.0f, 8.2f, K_PRIVATE },
		{ -6.4f, 8.2f, -2.0f, 12.0f, K_PRIVATE },
		{ -5.0f, 1.4f, -2.0f, 4.4f, K_TOILETS },
		{ 10.0f, 5.0f, 14.0f, 9.0f, K_STAFF },
	}, {
		{ GAP_FRONT, 0.0f, 0.0f, true, 1.8f },
		{ GAP_OPEN, 1.0f, 4.4f, true, 3.0f },
		{ GAP_DOORWAY, 6.5f, 4.4f, true, 1.2f },
		{ GAP_DOORWAY, -2.0f, 6.3f, false, 1.1f },
		{ GAP_DOORWAY, -2.0f, 10.1f, false, 1.1f },
		{ GAP_DOORWAY, -2.0f, 2.9f, false, 1.1f },
		{ GAP_DOORWAY, 10.0f, 7.0f, false, 1.1f },
		{ GAP_WINDOW, 0.16f, 12.0f, true, 3.4f },
		{ GAP_WINDOW, 4.0f, 12.0f, true, 3.4f },
		{ GAP_WINDOW, 7.84f, 12.0f, true, 3.4f },
		{ GAP_WINDOW, 6.5f, -0.4f, true, 2.4f },
		{ GAP_WINDOW, -6.4f, 6.3f, false, 1.8f },
		{ GAP_WINDOW, -6.4f, 10.1f, false, 1.8f },
	}, 0.0f, 1.7f },
	// L_OFFICE_SUITE: work: a few good rooms
	{ {
		{ 0.0f, 0.0f, 5.0f, 5.0f, K_RECEPTION },
		{ 5.0f, 0.0f, 10.0f, 5.4f, K_BOSS },
		{ -5.4f, 0.0f, 0.0f, 5.0f, K_MEETING },
		{ 0.0f, 5.0f, 4.6f, 9.0f, K_PRIVATE },
		{ -2.8f, 5.0f, 0.0f, 7.8f, K_TOILETS },
		{ 4.6f, 5.4f, 8.6f, 9.0f, K_STAFF },
	}, {
		{ GAP_FRONT, 1.4f, 0.0f, true, 1.7f },
		{ GAP_DOORWAY, 5.0f, 2.5f, false, 1.2f },
		{ GAP_DOORWAY, 0.0f, 2.5f, false, 1.3f },
		{ GAP_DOORWAY, 2.3f, 5.0f, true, 1.1f },
		{ GAP_DOORWAY, 0.0f, 6.4f, false, 1.1f },
		{ GAP_DOORWAY, 4.6f, 7.2f, false, 1.1f },
		{ GAP_WINDOW, 3.85f, 0.0f, true, 1.8f },
		{ GAP_WINDOW, 7.5f, 0.0f, true, 2.4f },
		{ GAP_WINDOW, 10.0f, 2.7f, false, 2.2f },
		{ GAP_WINDOW, -2.7f, 0.0f, true, 2.6f },
		{ GAP_WINDOW, 2.3f, 9.0f, true, 1.8f },
		{ GAP_WINDOW, 6.6f, 9.0f, true, 1.6f },
	}, 1.4f, 1.7f },
	// L_OFFICE_BUREAU: work: two rooms of desks, one above the other
	{ {
		{ 0.0f, 0.0f, 4.6f, 8.0f, K_RECEPTION },
		{ 4.6f, 0.0f, 12.0f, 5.0f, K_OFFICE },
		{ 4.6f, 5.0f, 12.0f, 10.0f, K_OFFICE },
		{ 0.0f, 8.0f, 4.6f, 11.4f, K_STAFF },
		{ -2.8f, 4.0f, 0.0f, 6.8f, K_TOILETS },
		{ -3.4f, 0.4f, 0.0f, 4.0f, K_ARCHIVE },
	}, {
		{ GAP_FRONT, 1.4f, 0.0f, true, 1.7f },
		{ GAP_OPEN, 4.6f, 2.5f, false, 2.2f },
		{ GAP_DOORWAY, 4.6f, 6.5f, false, 1.3f },
		{ GAP_DOORWAY, 2.3f, 8.0f, true, 1.1f },
		{ GAP_DOORWAY, 0.0f, 5.4f, false, 1.1f },
		{ GAP_DOORWAY, 0.0f, 2.2f, false, 1.0f },
		{ GAP_WINDOW, 8.3f, 0.0f, true, 3.4f },
		{ GAP_WINDOW, 12.0f, 2.5f, false, 2.6f },
		{ GAP_WINDOW, 12.0f, 7.5f, false, 2.6f },
		{ GAP_WINDOW, 8.3f, 10.0f, true, 3.4f },
		{ GAP_WINDOW, 2.3f, 11.4f, true, 1.8f },
	}, 1.4f, 1.7f },
	// L_DEPOT_LONG: work: one long hall
	{ {
		{ 0.0f, 0.0f, 9.0f, 24.0f, K_DEPOT },
		{ 9.0f, 0.0f, 13.4f, 4.4f, K_PRIVATE },
		{ 9.0f, 4.4f, 12.0f, 7.2f, K_TOILETS },
		{ 9.0f, 7.2f, 13.4f, 11.2f, K_STAFF },
	}, {
		{ GAP_FRONT, 2.6f, 0.0f, true, 2.2f },
		{ GAP_DOORWAY, 9.0f, 2.2f, false, 1.2f },
		{ GAP_DOORWAY, 9.0f, 5.8f, false, 1.1f },
		{ GAP_DOORWAY, 9.0f, 9.2f, false, 1.2f },
		{ GAP_WINDOW, 0.0f, 4.8f, false, 3.0f },
		{ GAP_WINDOW, 0.0f, 12.0f, false, 3.0f },
		{ GAP_WINDOW, 0.0f, 19.2f, false, 3.0f },
		{ GAP_WINDOW, 4.5f, 24.0f, true, 3.0f },
		{ GAP_WINDOW, 11.2f, 0.0f, true, 1.8f },
		{ GAP_WINDOW, 13.4f, 9.2f, false, 1.6f },
	}, 2.6f, 1.7f },
	// L_DEPOT_SMALL: work: a store and an office
	{ {
		{ 0.0f, 0.0f, 9.0f, 9.0f, K_DEPOT },
		{ 0.0f, 9.0f, 4.4f, 12.8f, K_PRIVATE },
		{ 4.4f, 9.0f, 7.2f, 11.8f, K_TOILETS },
	}, {
		{ GAP_FRONT, 2.2f, 0.0f, true, 2.0f },
		{ GAP_DOORWAY, 2.2f, 9.0f, true, 1.2f },
		{ GAP_DOORWAY, 5.8f, 9.0f, true, 1.1f },
		{ GAP_WINDOW, 7.2f, 0.0f, true, 2.6f },
		{ GAP_WINDOW, 0.0f, 4.5f, false, 3.0f },
		{ GAP_WINDOW, 9.0f, 4.5f, false, 3.0f },
		{ GAP_WINDOW, 2.2f, 12.8f, true, 1.8f },
	}, 2.2f, 1.7f },
	// L_DEPOT_ELL: work: a hall round the corner
	{ {
		{ 0.0f, 0.0f, 8.0f, 16.0f, K_DEPOT },
		{ 8.0f, 7.0f, 17.0f, 16.0f, K_DEPOT },
		{ 8.0f, 0.0f, 12.6f, 4.0f, K_PRIVATE },
		{ 8.0f, 4.0f, 11.0f, 7.0f, K_TOILETS },
	}, {
		{ GAP_FRONT, 2.6f, 0.0f, true, 2.2f },
		{ GAP_OPEN, 8.0f, 11.5f, false, 4.4f },
		{ GAP_DOORWAY, 8.0f, 2.0f, false, 1.2f },
		{ GAP_DOORWAY, 8.0f, 5.5f, false, 1.1f },
		{ GAP_WINDOW, 0.0f, 4.0f, false, 3.0f },
		{ GAP_WINDOW, 0.0f, 12.0f, false, 3.0f },
		{ GAP_WINDOW, 4.0f, 16.0f, true, 3.0f },
		{ GAP_WINDOW, 12.5f, 16.0f, true, 3.0f },
		{ GAP_WINDOW, 17.0f, 11.5f, false, 3.0f },
		{ GAP_WINDOW, 10.3f, 0.0f, true, 1.8f },
	}, 2.6f, 1.7f },
	// L_WORKSHOP_TWO: work: two sheds, one behind the other
	{ {
		{ 0.0f, 0.0f, 8.0f, 9.0f, K_WORKS },
		{ 8.0f, 1.0f, 15.0f, 9.0f, K_WORKS },
		{ 0.0f, 9.0f, 6.0f, 13.0f, K_STOCK },
		{ 8.0f, 9.0f, 12.4f, 13.0f, K_PRIVATE },
		{ 12.4f, 9.0f, 15.0f, 11.8f, K_TOILETS },
	}, {
		{ GAP_FRONT, 2.0f, 0.0f, true, 2.0f },
		{ GAP_OPEN, 8.0f, 5.0f, false, 3.4f },
		{ GAP_OPEN, 3.0f, 9.0f, true, 2.4f },
		{ GAP_DOORWAY, 10.2f, 9.0f, true, 1.2f },
		{ GAP_DOORWAY, 13.7f, 9.0f, true, 1.1f },
		{ GAP_WINDOW, 6.24f, 0.0f, true, 2.4f },
		{ GAP_WINDOW, 0.0f, 4.5f, false, 2.8f },
		{ GAP_WINDOW, 11.5f, 1.0f, true, 3.0f },
		{ GAP_WINDOW, 15.0f, 5.0f, false, 2.8f },
		{ GAP_WINDOW, 3.0f, 13.0f, true, 2.0f },
		{ GAP_WINDOW, 10.2f, 13.0f, true, 1.8f },
	}, 2.0f, 1.7f },
	// L_FACTORY_LONG: work: machines in a long hall
	{ {
		{ 0.0f, 0.0f, 10.0f, 18.0f, K_WORKS },
		{ -6.0f, 0.0f, 0.0f, 7.0f, K_STOCK },
		{ -5.0f, 7.0f, 0.0f, 11.4f, K_STAFF },
		{ -3.2f, 11.4f, 0.0f, 14.2f, K_TOILETS },
		{ 10.0f, 1.0f, 14.4f, 5.4f, K_PRIVATE },
	}, {
		{ GAP_FRONT, 2.4f, 0.0f, true, 2.0f },
		{ GAP_OPEN, 0.0f, 3.5f, false, 2.6f },
		{ GAP_DOORWAY, 0.0f, 9.2f, false, 1.2f },
		{ GAP_DOORWAY, 0.0f, 12.8f, false, 1.1f },
		{ GAP_DOORWAY, 10.0f, 3.2f, false, 1.2f },
		{ GAP_WINDOW, 7.5f, 0.0f, true, 3.0f },
		{ GAP_WINDOW, 5.0f, 18.0f, true, 3.0f },
		{ GAP_WINDOW, 10.0f, 9.0f, false, 3.0f },
		{ GAP_WINDOW, 10.0f, 15.3f, false, 3.0f },
		{ GAP_WINDOW, -3.0f, 0.0f, true, 2.4f },
		{ GAP_WINDOW, 14.4f, 3.2f, false, 1.8f },
	}, 2.4f, 1.7f },
	// L_FACTORY_YARD: work: machines in a broad hall
	{ {
		{ 0.0f, 0.0f, 16.0f, 10.0f, K_WORKS },
		{ 0.0f, 10.0f, 6.0f, 15.0f, K_STOCK },
		{ 6.0f, 10.0f, 10.6f, 14.0f, K_STAFF },
		{ 10.6f, 10.0f, 13.4f, 13.0f, K_TOILETS },
		{ 16.0f, 0.0f, 20.4f, 4.4f, K_PRIVATE },
	}, {
		{ GAP_FRONT, 2.4f, 0.0f, true, 2.0f },
		{ GAP_OPEN, 3.0f, 10.0f, true, 2.6f },
		{ GAP_DOORWAY, 8.3f, 10.0f, true, 1.2f },
		{ GAP_DOORWAY, 12.0f, 10.0f, true, 1.1f },
		{ GAP_DOORWAY, 16.0f, 2.2f, false, 1.2f },
		{ GAP_WINDOW, 6.4f, 0.0f, true, 3.0f },
		{ GAP_WINDOW, 12.8f, 0.0f, true, 3.0f },
		{ GAP_WINDOW, 0.0f, 5.0f, false, 3.0f },
		{ GAP_WINDOW, 16.0f, 8.0f, false, 3.0f },
		{ GAP_WINDOW, 3.0f, 15.0f, true, 2.4f },
		{ GAP_WINDOW, 18.2f, 0.0f, true, 1.8f },
	}, 2.4f, 1.7f },
	// L_ANNEX: the bedroom beside the front room
	{ {
		{ 0.0f, 0.0f, 4.6f, 4.8f, K_LIVING },
		{ 0.0f, 4.8f, 3.6f, 7.6f, K_KITCHEN },
		{ -3.8f, 0.0f, 0.0f, 3.8f, K_BED },
		{ -2.6f, 3.8f, 0.0f, 6.2f, K_BATH },
	}, {
		{ GAP_FRONT, 1.1f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 1.8f, 4.8f, true, 1.1f },
		{ GAP_DOORWAY, 0.0f, 1.9f, false, 1.1f },
		{ GAP_DOORWAY, 0.0f, 5.5f, false, 1.1f },
		{ GAP_WINDOW, 3.45f, 0.0f, true, 1.5f },
		{ GAP_WINDOW, 4.6f, 2.4f, false, 1.4f },
		{ GAP_WINDOW, 1.8f, 7.6f, true, 1.2f },
		{ GAP_WINDOW, -1.9f, 0.0f, true, 1.4f },
	}, 1.1f, 1.7f },
	// L_LOFTLET: a broad room, two small ones behind
	{ {
		{ 0.0f, 0.0f, 6.0f, 4.2f, K_LIVING_KITCHEN },
		{ 0.0f, 4.2f, 3.6f, 7.8f, K_BED },
		{ 3.6f, 4.2f, 6.0f, 6.8f, K_BATH },
	}, {
		{ GAP_FRONT, 4.8f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 1.8f, 4.2f, true, 1.1f },
		{ GAP_DOORWAY, 4.8f, 4.2f, true, 1.1f },
		{ GAP_WINDOW, 1.8f, 0.0f, true, 1.7f },
		{ GAP_WINDOW, 0.0f, 2.1f, false, 1.2f },
		{ GAP_WINDOW, 1.8f, 7.8f, true, 1.3f },
	}, 4.8f, 1.7f },
	// L_FOURSQUARE: the dining room to the street
	{ {
		{ 0.0f, 0.0f, 5.4f, 5.0f, K_LIVING },
		{ 5.4f, 0.0f, 9.0f, 5.0f, K_DINING },
		{ 5.4f, 5.0f, 9.0f, 8.4f, K_KITCHEN },
		{ 3.6f, 5.0f, 5.4f, 9.8f, K_HALL },
		{ -0.8f, 5.0f, 3.6f, 9.2f, K_BED },
		{ 0.0f, 9.8f, 5.4f, 13.4f, K_BED },
		{ 5.4f, 8.4f, 8.0f, 11.0f, K_BATH },
	}, {
		{ GAP_FRONT, 1.1f, 0.0f, true, 1.0f },
		{ GAP_OPEN, 5.4f, 2.5f, false, 2.0f },
		{ GAP_DOORWAY, 7.2f, 5.0f, true, 1.2f },
		{ GAP_DOORWAY, 4.5f, 5.0f, true, 1.1f },
		{ GAP_DOORWAY, 3.6f, 7.1f, false, 1.1f },
		{ GAP_DOORWAY, 4.5f, 9.8f, true, 1.1f },
		{ GAP_DOORWAY, 5.4f, 9.1f, false, 1.1f },
		{ GAP_WINDOW, 4.05f, 0.0f, true, 1.9f },
		{ GAP_WINDOW, 7.2f, 0.0f, true, 1.8f },
		{ GAP_WINDOW, 9.0f, 6.7f, false, 1.2f },
		{ GAP_WINDOW, -0.8f, 7.1f, false, 1.5f },
		{ GAP_WINDOW, 2.7f, 13.4f, true, 1.6f },
	}, 1.1f, 1.7f },
	// L_CRANK: the table behind the living room
	{ {
		{ 0.0f, 0.0f, 1.8f, 6.4f, K_HALL },
		{ 1.8f, 0.0f, 7.4f, 5.0f, K_LIVING },
		{ 1.8f, 5.0f, 5.4f, 8.6f, K_DINING },
		{ 5.4f, 5.0f, 8.8f, 8.6f, K_KITCHEN },
		{ -4.2f, 0.0f, 0.0f, 3.8f, K_BED },
		{ -2.8f, 3.8f, 0.0f, 6.4f, K_BATH },
		{ -2.6f, 6.4f, 1.8f, 10.4f, K_BED },
	}, {
		{ GAP_FRONT, 0.9f, 0.0f, true, 1.0f },
		{ GAP_DOORWAY, 1.8f, 2.5f, false, 1.4f },
		{ GAP_OPEN, 3.6f, 5.0f, true, 2.0f },
		{ GAP_DOORWAY, 5.4f, 6.8f, false, 1.2f },
		{ GAP_DOORWAY, 0.0f, 1.9f, false, 1.1f },
		{ GAP_DOORWAY, 0.0f, 5.1f, false, 1.1f },
		{ GAP_DOORWAY, 0.9f, 6.4f, true, 1.1f },
		{ GAP_WINDOW, 4.6f, 0.0f, true, 2.2f },
		{ GAP_WINDOW, 7.4f, 2.5f, false, 1.6f },
		{ GAP_WINDOW, 3.6f, 8.6f, true, 1.5f },
		{ GAP_WINDOW, -2.1f, 0.0f, true, 1.6f },
		{ GAP_WINDOW, -0.4f, 10.4f, true, 1.6f },
	}, 0.9f, 1.7f },
	// L_WINDMILL: a cross of rooms round the hall
	{ {
		{ -1.2f, 0.0f, 1.2f, 8.0f, K_HALL },
		{ 1.2f, 0.0f, 8.0f, 6.0f, K_LIVING },
		{ -6.0f, 0.0f, -1.2f, 4.6f, K_DINING },
		{ -5.4f, 4.6f, -1.2f, 8.0f, K_KITCHEN },
		{ 1.2f, 6.0f, 5.8f, 10.4f, K_BED },
		{ -3.4f, 8.0f, 1.2f, 12.2f, K_BED },
		{ 5.8f, 6.0f, 8.6f, 8.8f, K_BATH },
	}, {
		{ GAP_FRONT, 0.0f, 0.0f, true, 1.1f },
		{ GAP_OPEN, 1.2f, 3.0f, false, 2.2f },
		{ GAP_DOORWAY, -1.2f, 2.3f, false, 1.4f },
		{ GAP_DOORWAY, -3.3f, 4.6f, true, 1.2f },
		{ GAP_DOORWAY, 1.2f, 7.0f, false, 1.1f },
		{ GAP_DOORWAY, 0.0f, 8.0f, true, 1.1f },
		{ GAP_DOORWAY, 5.8f, 7.4f, false, 1.1f },
		{ GAP_WINDOW, 4.6f, 0.0f, true, 2.8f },
		{ GAP_WINDOW, 8.0f, 3.0f, false, 2.0f },
		{ GAP_WINDOW, -3.6f, 0.0f, true, 2.2f },
		{ GAP_WINDOW, -5.4f, 6.3f, false, 1.2f },
		{ GAP_WINDOW, 3.5f, 10.4f, true, 1.7f },
		{ GAP_WINDOW, -1.1f, 12.2f, true, 1.7f },
	}, 0.0f, 1.7f },
	// L_RIVIERA: the dining room at the end of the hall
	{ {
		{ -2.0f, 0.0f, 2.0f, 6.0f, K_HALL },
		{ 2.0f, -0.6f, 10.8f, 6.0f, K_LIVING },
		{ -7.0f, 0.0f, -2.0f, 4.8f, K_STUDY },
		{ -2.0f, 6.0f, 3.4f, 10.6f, K_DINING },
		{ 3.4f, 6.0f, 8.0f, 10.4f, K_KITCHEN },
		{ -7.0f, 4.8f, -2.0f, 9.8f, K_BED },
		{ -10.2f, 5.4f, -7.0f, 8.6f, K_BATH },
	}, {
		{ GAP_FRONT, 0.0f, 0.0f, true, 1.5f },
		{ GAP_OPEN, 2.0f, 3.0f, false, 2.8f },
		{ GAP_DOORWAY, -2.0f, 2.4f, false, 1.4f },
		{ GAP_OPEN, 0.0f, 6.0f, true, 2.4f },
		{ GAP_DOORWAY, 3.4f, 8.2f, false, 1.4f },
		{ GAP_DOORWAY, -2.0f, 5.4f, false, 1.0f },
		{ GAP_DOORWAY, -7.0f, 7.0f, false, 1.2f },
		{ GAP_WINDOW, 6.4f, -0.6f, true, 3.4f },
		{ GAP_WINDOW, 10.8f, 2.7f, false, 2.6f },
		{ GAP_WINDOW, -4.5f, 0.0f, true, 2.4f },
		{ GAP_WINDOW, 0.7f, 10.6f, true, 2.4f },
		{ GAP_WINDOW, 5.7f, 10.4f, true, 1.6f },
		{ GAP_WINDOW, -4.5f, 9.8f, true, 2.2f },
	}, 0.0f, 1.9f },
	// L_OFFICE_NARROW: work: narrow, the boss at the back
	{ {
		{ 0.0f, 0.0f, 4.4f, 4.2f, K_RECEPTION },
		{ 0.0f, 4.2f, 6.4f, 12.0f, K_OFFICE },
		{ 0.0f, 12.0f, 6.4f, 16.4f, K_BOSS },
		{ 4.4f, 1.0f, 7.2f, 4.2f, K_TOILETS },
		{ 6.4f, 5.0f, 10.4f, 9.0f, K_STAFF },
	}, {
		{ GAP_FRONT, 1.3f, 0.0f, true, 1.5f },
		{ GAP_OPEN, 2.2f, 4.2f, true, 2.2f },
		{ GAP_DOORWAY, 3.2f, 12.0f, true, 1.2f },
		{ GAP_DOORWAY, 4.4f, 2.6f, false, 1.1f },
		{ GAP_DOORWAY, 6.4f, 7.0f, false, 1.1f },
		{ GAP_WINDOW, 3.4f, 0.0f, true, 1.5f },
		{ GAP_WINDOW, 0.0f, 6.54f, false, 2.6f },
		{ GAP_WINDOW, 0.0f, 10.05f, false, 2.6f },
		{ GAP_WINDOW, 3.2f, 16.4f, true, 2.6f },
	}, 1.3f, 1.7f },
	// L_OFFICE_PAIR: work: three private rooms round the reception
	{ {
		{ 0.0f, 0.0f, 6.0f, 5.0f, K_RECEPTION },
		{ -4.2f, 0.0f, 0.0f, 4.4f, K_PRIVATE },
		{ 0.0f, 5.0f, 4.4f, 9.2f, K_PRIVATE },
		{ 4.4f, 5.0f, 9.6f, 9.8f, K_BOSS },
		{ 6.0f, 2.0f, 8.8f, 5.0f, K_TOILETS },
	}, {
		{ GAP_FRONT, 1.4f, 0.0f, true, 1.6f },
		{ GAP_DOORWAY, 0.0f, 2.2f, false, 1.1f },
		{ GAP_DOORWAY, 2.2f, 5.0f, true, 1.1f },
		{ GAP_DOORWAY, 5.2f, 5.0f, true, 1.2f },
		{ GAP_DOORWAY, 6.0f, 3.5f, false, 1.1f },
		{ GAP_WINDOW, 4.8f, 0.0f, true, 1.9f },
		{ GAP_WINDOW, -2.1f, 0.0f, true, 2.2f },
		{ GAP_WINDOW, 2.2f, 9.2f, true, 1.8f },
		{ GAP_WINDOW, 7.0f, 9.8f, true, 2.4f },
		{ GAP_WINDOW, 9.6f, 7.4f, false, 2.0f },
	}, 1.4f, 1.7f },
	// L_DEPOT_THREE: work: three halls
	{ {
		{ 0.0f, 0.0f, 9.0f, 9.0f, K_DEPOT },
		{ 9.0f, 0.0f, 18.0f, 9.0f, K_DEPOT },
		{ 4.0f, 9.0f, 14.0f, 18.0f, K_DEPOT },
		{ -4.4f, 0.0f, 0.0f, 4.2f, K_PRIVATE },
		{ -3.0f, 4.2f, 0.0f, 7.0f, K_TOILETS },
	}, {
		{ GAP_FRONT, 2.4f, 0.0f, true, 2.2f },
		{ GAP_OPEN, 9.0f, 4.5f, false, 4.4f },
		{ GAP_OPEN, 6.5f, 9.0f, true, 3.4f },
		{ GAP_DOORWAY, 0.0f, 2.1f, false, 1.2f },
		{ GAP_DOORWAY, 0.0f, 5.6f, false, 1.1f },
		{ GAP_WINDOW, 7.2f, 0.0f, true, 3.0f },
		{ GAP_WINDOW, 13.5f, 0.0f, true, 3.0f },
		{ GAP_WINDOW, 18.0f, 4.5f, false, 3.0f },
		{ GAP_WINDOW, 9.0f, 18.0f, true, 3.0f },
		{ GAP_WINDOW, -2.2f, 0.0f, true, 1.8f },
	}, 2.4f, 1.7f },
	// L_WORKSHOP_DEEP: work: a long shed, small rooms beside it
	{ {
		{ 0.0f, 0.0f, 8.0f, 14.0f, K_WORKS },
		{ 8.0f, 8.0f, 12.0f, 14.0f, K_STOCK },
		{ 8.0f, 3.6f, 12.4f, 8.0f, K_PRIVATE },
		{ 8.0f, 0.6f, 11.0f, 3.6f, K_TOILETS },
	}, {
		{ GAP_FRONT, 2.2f, 0.0f, true, 2.0f },
		{ GAP_OPEN, 8.0f, 11.0f, false, 2.6f },
		{ GAP_DOORWAY, 8.0f, 5.8f, false, 1.2f },
		{ GAP_DOORWAY, 8.0f, 2.1f, false, 1.1f },
		{ GAP_WINDOW, 6.24f, 0.0f, true, 2.4f },
		{ GAP_WINDOW, 0.0f, 4.2f, false, 2.8f },
		{ GAP_WINDOW, 0.0f, 10.5f, false, 2.8f },
		{ GAP_WINDOW, 4.0f, 14.0f, true, 2.6f },
	}, 2.2f, 1.7f },
	// L_SHOP_CORNER: work: windows round a corner
	{ {
		{ 0.0f, 0.0f, 8.4f, 8.4f, K_SHOP },
		{ 8.4f, 3.0f, 12.0f, 8.4f, K_STOCK },
		{ 8.4f, 0.2f, 11.0f, 3.0f, K_TOILETS },
	}, {
		{ GAP_FRONT, 1.5f, 0.0f, true, 1.6f },
		{ GAP_DOORWAY, 8.4f, 5.7f, false, 1.2f },
		{ GAP_DOORWAY, 8.4f, 1.6f, false, 1.1f },
		{ GAP_WINDOW, 6.05f, 0.0f, true, 3.6f },
		{ GAP_WINDOW, 0.0f, 4.2f, false, 3.4f },
	}, 1.5f, 1.7f },
	// L_SHOP_LONG: work: the door in the middle, long
	{ {
		{ -4.6f, 0.0f, 4.6f, 12.0f, K_SHOP },
		{ -4.6f, 12.0f, 0.6f, 16.0f, K_STOCK },
		{ 0.6f, 12.0f, 3.4f, 14.8f, K_TOILETS },
	}, {
		{ GAP_FRONT, 0.0f, 0.0f, true, 1.8f },
		{ GAP_DOORWAY, -2.0f, 12.0f, true, 1.2f },
		{ GAP_DOORWAY, 2.0f, 12.0f, true, 1.1f },
		{ GAP_WINDOW, -3.05f, 0.0f, true, 2.6f },
		{ GAP_WINDOW, 3.05f, 0.0f, true, 2.6f },
	}, 0.0f, 1.7f },
	// L_SHOP_ELL: work: more of it round the corner
	{ {
		{ 0.0f, 0.0f, 7.0f, 7.0f, K_SHOP },
		{ 0.0f, 7.0f, 12.0f, 12.0f, K_SHOP },
		{ 7.0f, 3.0f, 11.0f, 7.0f, K_PRIVATE },
		{ 12.0f, 8.0f, 14.8f, 10.8f, K_TOILETS },
		{ 2.0f, 12.0f, 8.0f, 16.0f, K_STOCK },
	}, {
		{ GAP_FRONT, 1.5f, 0.0f, true, 1.7f },
		{ GAP_OPEN, 3.5f, 7.0f, true, 4.0f },
		{ GAP_DOORWAY, 9.0f, 7.0f, true, 1.1f },
		{ GAP_DOORWAY, 12.0f, 9.4f, false, 1.1f },
		{ GAP_DOORWAY, 5.0f, 12.0f, true, 1.2f },
		{ GAP_WINDOW, 5.05f, 0.0f, true, 3.4f },
		{ GAP_WINDOW, 0.0f, 3.5f, false, 3.0f },
	}, 1.5f, 1.7f },
	// L_SHOP_TWIN: work: two rooms, one shorter
	{ {
		{ 0.0f, 0.0f, 6.6f, 9.0f, K_SHOP },
		{ -6.2f, 0.0f, 0.0f, 7.0f, K_SHOP },
		{ 0.0f, 9.0f, 5.0f, 13.0f, K_STOCK },
		{ -3.0f, 7.0f, 0.0f, 9.8f, K_TOILETS },
	}, {
		{ GAP_FRONT, 1.4f, 0.0f, true, 1.6f },
		{ GAP_OPEN, 0.0f, 3.5f, false, 3.0f },
		{ GAP_DOORWAY, 2.5f, 9.0f, true, 1.2f },
		{ GAP_DOORWAY, -1.5f, 7.0f, true, 1.1f },
		{ GAP_WINDOW, 4.75f, 0.0f, true, 3.2f },
		{ GAP_WINDOW, -3.1f, 0.0f, true, 3.8f },
		{ GAP_WINDOW, -6.2f, 3.5f, false, 2.6f },
	}, 1.4f, 1.7f },
	// L_SHOP_BACKROOM: work: a second room behind the first
	{ {
		{ 0.0f, 0.0f, 7.6f, 6.4f, K_SHOP },
		{ 1.0f, 6.4f, 8.6f, 11.4f, K_SHOP },
		{ -3.6f, 1.4f, 0.0f, 5.6f, K_PRIVATE },
		{ 8.6f, 6.8f, 12.4f, 11.0f, K_STOCK },
		{ 7.6f, 2.0f, 10.4f, 4.8f, K_TOILETS },
	}, {
		{ GAP_FRONT, 1.5f, 0.0f, true, 1.6f },
		{ GAP_OPEN, 4.3f, 6.4f, true, 3.6f },
		{ GAP_DOORWAY, 0.0f, 3.5f, false, 1.1f },
		{ GAP_DOORWAY, 8.6f, 8.9f, false, 1.2f },
		{ GAP_DOORWAY, 7.6f, 3.4f, false, 1.1f },
		{ GAP_WINDOW, 5.32f, 0.0f, true, 3.6f },
		{ GAP_WINDOW, 4.8f, 11.4f, true, 2.4f },
	}, 1.5f, 1.7f },
	// L_SHOP_KIOSK: work: hardly more than a counter
	{ {
		{ 0.0f, 0.0f, 5.4f, 5.6f, K_SHOP },
		{ 5.4f, 0.4f, 8.6f, 3.6f, K_STOCK },
		{ 5.4f, 3.6f, 7.8f, 6.0f, K_TOILETS },
	}, {
		{ GAP_FRONT, 1.3f, 0.0f, true, 1.3f },
		{ GAP_DOORWAY, 5.4f, 2.0f, false, 1.1f },
		{ GAP_DOORWAY, 5.4f, 4.6f, false, 1.0f },
		{ GAP_WINDOW, 3.95f, 0.0f, true, 2.4f },
	}, 1.3f, 1.7f },
	// L_SHOP_ARCADE: work: broad in front, a bay behind
	{ {
		{ -8.0f, 0.0f, 8.0f, 6.0f, K_SHOP },
		{ -4.0f, 6.0f, 4.0f, 11.0f, K_SHOP },
		{ 4.0f, 6.0f, 8.0f, 10.0f, K_STOCK },
		{ -8.0f, 6.0f, -4.0f, 10.0f, K_PRIVATE },
		{ -1.4f, 11.0f, 1.4f, 13.8f, K_TOILETS },
	}, {
		{ GAP_FRONT, 0.0f, 0.0f, true, 1.9f },
		{ GAP_OPEN, 0.0f, 6.0f, true, 4.4f },
		{ GAP_DOORWAY, 6.0f, 6.0f, true, 1.2f },
		{ GAP_DOORWAY, -6.0f, 6.0f, true, 1.1f },
		{ GAP_DOORWAY, 0.0f, 11.0f, true, 1.1f },
		{ GAP_WINDOW, -5.6f, 0.0f, true, 4.0f },
		{ GAP_WINDOW, 5.6f, 0.0f, true, 4.0f },
		{ GAP_WINDOW, -8.0f, 3.0f, false, 2.6f },
		{ GAP_WINDOW, 8.0f, 3.0f, false, 2.6f },
	}, 0.0f, 1.7f },
	// L_CAFE_DEEP: work: tables to the very back
	{ {
		{ 0.0f, 0.0f, 7.0f, 11.0f, K_TABLES },
		{ 7.0f, 5.0f, 11.0f, 10.4f, K_GALLEY },
		{ 7.0f, 2.0f, 9.8f, 5.0f, K_TOILETS },
		{ 0.0f, 11.0f, 4.0f, 14.0f, K_STOCK },
	}, {
		{ GAP_FRONT, 1.5f, 0.0f, true, 1.6f },
		{ GAP_DOORWAY, 7.0f, 7.7f, false, 1.3f },
		{ GAP_DOORWAY, 7.0f, 3.5f, false, 1.1f },
		{ GAP_DOORWAY, 2.0f, 11.0f, true, 1.1f },
		{ GAP_WINDOW, 5.15f, 0.0f, true, 3.2f },
		{ GAP_WINDOW, 0.0f, 3.3f, false, 3.0f },
		{ GAP_WINDOW, 0.0f, 8.25f, false, 3.0f },
	}, 1.5f, 1.7f },
	// L_CAFE_TWO: work: two rooms full of tables
	{ {
		{ 0.0f, 0.0f, 7.0f, 7.0f, K_TABLES },
		{ 7.0f, 0.6f, 13.0f, 7.0f, K_TABLES },
		{ 2.0f, 7.0f, 8.0f, 11.4f, K_GALLEY },
		{ 8.0f, 7.0f, 10.8f, 9.8f, K_TOILETS },
	}, {
		{ GAP_FRONT, 1.5f, 0.0f, true, 1.6f },
		{ GAP_OPEN, 7.0f, 3.8f, false, 3.4f },
		{ GAP_DOORWAY, 4.5f, 7.0f, true, 1.3f },
		{ GAP_DOORWAY, 9.4f, 7.0f, true, 1.1f },
		{ GAP_WINDOW, 5.05f, 0.0f, true, 3.4f },
		{ GAP_WINDOW, 0.0f, 3.5f, false, 2.6f },
		{ GAP_WINDOW, 10.0f, 0.6f, true, 3.6f },
		{ GAP_WINDOW, 13.0f, 3.8f, false, 2.8f },
	}, 1.5f, 1.7f },
	// L_CAFE_SMALL: work: a few tables
	{ {
		{ 0.0f, 0.0f, 6.4f, 7.0f, K_TABLES },
		{ 6.4f, 1.6f, 10.0f, 5.8f, K_GALLEY },
		{ 0.0f, 7.0f, 2.6f, 9.6f, K_TOILETS },
	}, {
		{ GAP_FRONT, 1.3f, 0.0f, true, 1.4f },
		{ GAP_DOORWAY, 6.4f, 3.7f, false, 1.2f },
		{ GAP_DOORWAY, 1.3f, 7.0f, true, 1.0f },
		{ GAP_WINDOW, 4.75f, 0.0f, true, 2.8f },
		{ GAP_WINDOW, 0.0f, 3.5f, false, 2.6f },
	}, 1.3f, 1.7f },
	// L_CAFE_BACK: work: the kitchen right behind the counter
	{ {
		{ -4.6f, 0.0f, 4.6f, 7.6f, K_TABLES },
		{ -4.6f, 7.6f, 1.4f, 11.8f, K_GALLEY },
		{ 1.4f, 7.6f, 4.2f, 10.4f, K_TOILETS },
		{ -8.0f, 2.0f, -4.6f, 5.6f, K_STOCK },
	}, {
		{ GAP_FRONT, 0.0f, 0.0f, true, 1.7f },
		{ GAP_DOORWAY, -1.6f, 7.6f, true, 1.3f },
		{ GAP_DOORWAY, 2.8f, 7.6f, true, 1.1f },
		{ GAP_DOORWAY, -4.6f, 3.8f, false, 1.1f },
		{ GAP_WINDOW, -3.05f, 0.0f, true, 2.6f },
		{ GAP_WINDOW, 3.05f, 0.0f, true, 2.6f },
		{ GAP_WINDOW, 4.6f, 3.8f, false, 2.8f },
	}, 0.0f, 1.7f },
};

// ------------------------------------------------------------- styles

enum { LIGHT_SHADE, LIGHT_FAN, LIGHT_CHANDELIER, LIGHT_BULB, LIGHT_STRIP };

struct HomeStyle {
	int wealth;               // 1 run-down, 2 cheap, 3 ordinary, 4 good, 5 rich
	float height, windowLow;
	int living, bed, hall, kitchen, bath, study;        // walls
	int floorLiving, floorBed, floorKitchen, floorBath;
	int ceiling, trim, skirt, door, pane, cupboard, top;
	int sofa, chair, coffee, tv, bedPiece, table;
	int light, rug, art;      // rug -1 none, art: a texture, or -1 for the paintings
	uint32 lamp;              // colour of the light
	int trade;                // none for a home
	const char *name;
};

enum { TRADE_NONE, TRADE_DESKS, TRADE_SCREENS, TRADE_STORAGE, TRADE_FREIGHT, TRADE_CIGARS, TRADE_PRINTING, TRADE_REPAIRS,
	TRADE_CLOTHES, TRADE_SHOES, TRADE_TOOLS, TRADE_BIKES, TRADE_RECORDS, TRADE_BOOKS, TRADE_DRUGS, TRADE_FOOD, TRADE_TVS, TRADE_JEWELS,
	TRADE_CAFE, TRADE_DINER };

enum { S_HAITI, S_SQUAT, S_SHACK, S_CUBAN, S_CUBAN_BLUE, S_BLOCK, S_ALLEY, S_MOTEL, S_PLAIN, S_WHITE, S_PINK, S_YELLOW,
	S_DECO_BLUE, S_DECO_PINK, S_DECO_GREEN, S_DECO_BLACK, S_STONE, S_MODERN, S_TOWER, S_OFFICE,
	S_VILLA, S_VILLA_SUN, S_COLONIAL, S_MANSION, S_ENGLISH, S_BARON,
	// where people work
	S_INSURANCE, S_LAWYERS, S_BROKERS, S_ACCOUNTS, S_TRAVEL, S_COUNCIL, S_MARINE, S_STORAGE,
	S_STORAGE_BLUE, S_FREIGHT, S_CIGARS, S_PRINTERS, S_REPAIRS, S_CLOTHES, S_SHOES, S_TOOLS,
	S_BIKES, S_RECORDS, S_BOOKS, S_DRUGS, S_FOOD, S_TVS, S_JEWELS, S_CAFE,
	S_DINER, S_BAR_GRILL,
	NUM_STYLES };

static const HomeStyle homeStyles[NUM_STYLES] = {
	// S_HAITI: stained plaster, bare boards
	{ 1, 2.9f, 1.0f, T_STAINED, T_DAMP, T_STAINED, T_STAINED, T_GREY_DAMP, T_STAINED, T_FLOORBOARDS, T_FLOORBOARDS, T_CONCRETE, T_CONCRETE,
		T_CEILING_ROT, T_WOOD, -1, T_DOOR_OLD, T_PANE_BARS, T_CUPBOARD, T_WOOD, P_BENCH, P_CRATE, P_CRATE, P_TV_STAND, P_BED_PINE, P_TABLE_FOLDING,
		LIGHT_BULB, -1, T_ART_CLOTH, 0xFFE0A8 },
	// S_SQUAT
	{ 1, 2.9f, 1.1f, T_SMEARED, T_GREY_DAMP, T_DAMP, T_DAMP, T_GREY_DAMP, T_DAMP, T_FILTHY, T_CONCRETE, T_OLD_TILES, T_CONCRETE,
		T_CEILING_ROT, T_WOOD, -1, T_DOOR_OLD, T_PANE_OLD, T_CUPBOARD, T_CHROME, P_SOFA_BLACK, P_BOX, P_CRATE, P_TV_STAND, P_BED_PINE, P_TABLE_FOLDING,
		LIGHT_BULB, -1, T_ART_BLOCKS, 0xDCE8C8 },
	// S_SHACK: all planks
	{ 1, 2.9f, 1.0f, T_BOARDS, T_BOARDS, T_BOARDS, T_BOARDS, T_BOARDS, T_BOARDS, T_PLANKS, T_PLANKS, T_PLANKS, T_PLANKS,
		T_JETTY, T_JETTY, -1, T_FRONT_SHACK, T_PANE_OLD, T_WOOD, T_WOOD, P_BENCH, P_CRATE, P_CRATE, P_TV_STAND, P_BED_PINE, P_TABLE_CHECK,
		LIGHT_BULB, T_RUG_INDIAN, T_ART_BEACH, 0xFFD090 },
	// S_CUBAN
	{ 2, 2.9f, 0.95f, T_STUCCO, T_PINK_WASH, T_STUCCO, T_PLASTER, T_TILE_ROSE, T_PLASTER, T_PATCH_PEACH, T_FLOORBOARDS, T_COFFEE, T_TILE_ROSE,
		T_CEILING, T_PLASTER, T_ROSEWOOD, T_DOOR_OLD, T_PANE_HAVANA, T_CUPBOARD, T_WOOD, P_SOFA_BLACK, P_CHAIR_TUBE, P_COFFEE_RED, P_TV_STAND, P_BED_PINE, P_TABLE_WOOD,
		LIGHT_FAN, T_RUG_INDIAN, T_ART_LADY, 0xFFE4B4 },
	// S_CUBAN_BLUE
	{ 2, 2.9f, 0.95f, T_PLASTER_ROUGH, T_PLASTER, T_PLASTER_ROUGH, T_PLASTER_ROUGH, T_TILE_BLUE, T_PLASTER, T_COFFEE, T_FLOORBOARDS, T_LINO, T_TILE_BLUE,
		T_CEILING, T_PLASTER, T_ROSEWOOD, T_DOOR_WHITE, T_PANE_HAVANA, T_CABINET, T_WOOD, P_SOFA_BLACK, P_CHAIR_TUBE, P_COFFEE_RED, P_TV_RED, P_BED_PINE, P_TABLE_WOOD,
		LIGHT_FAN, T_RUG_INDIAN, T_ART_LADY, 0xFFE8C0 },
	// S_BLOCK: a big block of flats
	{ 2, 2.9f, 1.0f, T_PLASTER_ROUGH, T_PLASTER, T_GREY_DAMP, T_PLASTER_ROUGH, T_TILE_WHITE, T_PLASTER, T_LINO, T_CARPET_GREY, T_LINO, T_OLD_TILES,
		T_CEILING, T_PLASTER, T_PLASTER, T_DOOR_WHITE, T_PANE_HAVANA, T_CABINET, T_CHROME, P_SOFA_BLACK, P_CHAIR_OFFICE, P_COFFEE_RED, P_TV_RED, P_BED_PINE, P_TABLE_CHECK,
		LIGHT_SHADE, -1, T_ART_BLOCKS, 0xFFECD0 },
	// S_ALLEY: peeling green
	{ 2, 2.9f, 1.2f, T_PEELING, T_PEELING, T_PEELING, T_PEELING, T_TILE_GREEN, T_PEELING, T_OLD_TILES, T_FLOORBOARDS, T_OLD_TILES, T_CONCRETE,
		T_CEILING_ROT, T_WOOD, -1, T_DOOR_OLD, T_PANE_OLD, T_CUPBOARD, T_CHROME, P_SOFA_BLACK, P_CHAIR_OFFICE, P_CRATE, P_TV_RED, P_BED_PINE, P_TABLE_FOLDING,
		LIGHT_BULB, -1, T_ART_BLOCKS, 0xE8F0C0 },
	// S_MOTEL
	{ 2, 2.9f, 0.9f, T_PANEL_MAPLE, T_PANEL_MAPLE, T_PANEL_MAPLE, T_CREAM, T_TILE_AQUA, T_CREAM, T_CARPET_GOLD, T_CARPET_GOLD, T_LINO, T_TILE_AQUA,
		T_CEILING, T_WOOD, T_WOOD, T_DOOR_BROWN, T_PANE_MOTEL, T_CABINET, T_WOOD, P_SOFA_BLACK, P_CHAIR_TUBE, P_COFFEE_RED, P_TV_RED, P_BED_TEAK, P_TABLE_CHECK,
		LIGHT_SHADE, -1, T_ART_BEACH, 0xFFDCA8 },
	// S_PLAIN: like the first flat
	{ 3, 2.9f, 0.9f, T_BANK_GREEN, T_ABSTRACT, T_DAMASK, T_CREAM, T_TILE_WHITE, T_CREAM, T_PARQUET, T_CARPET_CREAM, T_CHECK_PEACH, T_MARBLE_BLUE,
		T_CEILING, T_PLASTER, T_PLASTER, T_DOOR_WHITE, T_PANE_SASH, T_CUPBOARD, T_ROSEWOOD, P_SOFA_LEATHER, P_CHAIR_LEATHER, P_COFFEE_RED, P_TV_BOARD, P_BED_TEAK, P_TABLE_WOOD,
		LIGHT_SHADE, T_RUG_INDIAN, -1, 0xFFEAC4 },
	// S_WHITE
	{ 3, 2.9f, 0.9f, T_PLASTER, T_BANK_BLUE, T_PLASTER, T_PLASTER, T_TILE_SUBWAY, T_PLASTER, T_PARQUET_RED, T_CARPET_BLUE, T_CHECK_BLACK, T_CHECK_BLACK,
		T_CEILING_CLEAN, T_WHITE, T_WHITE, T_DOOR_WHITE, T_PANE_SASH, T_CABINET, T_MARBLE_BLACK, P_SOFA_BLACK, P_CHAIR_TUBE, P_COFFEE_RED, P_TV_BOARD, P_BED_TEAK, P_TABLE_CHECK,
		LIGHT_SHADE, T_RUG_BLOCKS, T_ART_BLOCKS, 0xFFF0D8 },
	// S_PINK
	{ 3, 2.9f, 0.9f, T_PINK_WASH, T_PLASTER, T_PINK_WASH, T_CREAM, T_TILE_ROSE, T_CREAM, T_CARPET_CREAM, T_CARPET_PINK, T_LINO, T_TILE_ROSE,
		T_CEILING, T_WHITE, T_WHITE, T_DOOR_WHITE, T_PANE_CURTAIN, T_PALE_WOOD, T_MARBLE_ROSE, P_SOFA_WHITE, P_CHAIR_TUBE, P_COFFEE_VASE, P_TV_STAND, P_BED_PINE, P_TABLE_WOOD,
		LIGHT_SHADE, T_RUG_RED, T_ART_BEACH, 0xFFE4CC },
	// S_YELLOW
	{ 3, 2.9f, 0.9f, T_CREAM, T_TRIM_CREAM, T_CREAM, T_CREAM, T_TILE_GREY, T_CREAM, T_TERRACOTTA, T_PARQUET, T_TERRACOTTA, T_TILE_GREY,
		T_CEILING, T_WOOD, T_WOOD, T_DOOR_BROWN, T_PANE_HAVANA, T_CUPBOARD, T_TILE_BLUE, P_SOFA_BEIGE, P_CHAIR_BEIGE, P_COFFEE_RED, P_TV_BOARD, P_BED_TEAK, P_TABLE_WOOD,
		LIGHT_FAN, T_RUG_INDIAN, T_ART_LADY, 0xFFE2B0 },
	// S_DECO_BLUE
	{ 4, 3.0f, 0.8f, T_TRIM_BLUE, T_BANK_BLUE, T_DECO, T_PLASTER, T_TILE_BLUE, T_DECO, T_CHECK_BLACK, T_CARPET_BLUE, T_CHECK_BLACK, T_TILE_BLUE,
		T_CEILING_CLEAN, T_WHITE, T_WHITE, T_DOOR_WHITE, T_PANE_BLUE, T_PALE_WOOD, T_MARBLE_BLACK, P_SOFA_BLACK, P_CHAIR_TUBE, P_COFFEE_ROUND, P_TV_STAND, P_BED_MODERN, P_TABLE_BAR,
		LIGHT_FAN, T_RUG_BLOCKS, T_ART_DECO, 0xF4F0E0 },
	// S_DECO_PINK
	{ 4, 3.0f, 0.8f, T_PLASTER, T_ABSTRACT, T_PINK_WASH, T_PLASTER, T_TILE_ROSE, T_PLASTER, T_MARBLE_ROSE, T_CARPET_PINK, T_MARBLE_ROSE, T_MARBLE_ROSE,
		T_CEILING_CLEAN, T_WHITE, T_WHITE, T_DOOR_WHITE, T_PANE_CURTAIN, T_PALE_WOOD, T_MARBLE_BLACK, P_SOFA_WHITE, P_CHAIR_TUBE, P_COFFEE_VASE, P_TV_STAND, P_BED_MODERN, P_TABLE_BAR,
		LIGHT_SHADE, T_RUG_RED, T_ART_BLOCKS, 0xFFE0D8 },
	// S_DECO_GREEN
	{ 4, 3.0f, 0.8f, T_TRIM_GREEN, T_BANK_GREEN, T_TRIM_GREEN, T_CREAM, T_TILE_GREEN, T_TRIM_GREEN, T_CHECK_GREEN, T_CARPET_CREAM, T_CHECK_GREEN, T_CHECK_GREEN,
		T_CEILING_CLEAN, T_WHITE, T_WHITE, T_DOOR_BROWN, T_PANE_VILLA, T_CUPBOARD, T_MARBLE_BLACK, P_SOFA_CLUB, P_CHAIR_WING, P_COFFEE_ROUND, P_TV_BOARD, P_BED_TEAK, P_TABLE_BAR,
		LIGHT_FAN, -1, T_ART_DECO, 0xFFEFC8 },
	// S_DECO_BLACK
	{ 4, 3.0f, 0.8f, T_CREAM, T_TRIM_CREAM, T_MARBLE_BLACK, T_CREAM, T_MARBLE_BLACK, T_CREAM, T_MARBLE_WHITE, T_CARPET_DARK, T_CHECK_BLACK, T_MARBLE_WHITE,
		T_CEILING_CLEAN, T_WALNUT, T_WALNUT, T_DOOR_BROWN, T_PANE_VILLA, T_WALNUT, T_MARBLE_BLACK, P_SOFA_LEATHER, P_CHAIR_LEATHER, P_COFFEE_GLASS, P_TV_BOARD, P_BED_MODERN, P_TABLE_BAR,
		LIGHT_SHADE, T_RUG_BLOCKS, T_ART_DECO, 0xFFE6BC },
	// S_STONE: slate and orange stone
	{ 4, 3.0f, 0.8f, T_PLASTER, T_CHEVRON, T_CHEVRON, T_PLASTER, T_TILE_GREY, T_CHEVRON, T_MOSAIC, T_CARPET_GOLD, T_MOSAIC, T_TILE_GREY,
		T_CEILING_CLEAN, T_WALNUT, T_WALNUT, T_DOOR_BROWN, T_PANE_ROOM, T_SAPELE, T_MARBLE_BLACK, P_SOFA_BEIGE, P_CHAIR_BEIGE, P_COFFEE_ROUND, P_TV_BOARD, P_BED_TEAK, P_TABLE_WOOD,
		LIGHT_SHADE, T_RUG_BLOCKS, T_ART_CLOTH, 0xFFE0B4 },
	// S_MODERN: white and black
	{ 4, 3.0f, 0.7f, T_WHITE, T_ABSTRACT, T_WHITE, T_WHITE, T_TILE_SUBWAY, T_CORK, T_CARPET_GREY, T_CARPET_GREY, T_CHECK_BLACK, T_CHECK_BLACK,
		T_CEILING_CLEAN, T_CHROME, T_WHITE, T_DOOR_WHITE, T_PANE_TALL, T_WHITE, T_MARBLE_BLACK, P_SOFA_WHITE, P_CHAIR_TUBE, P_COFFEE_VASE, P_TV_STAND, P_BED_MODERN, P_TABLE_CHECK,
		LIGHT_SHADE, T_RUG_RED, T_ART_BLOCKS, 0xF6F6FF },
	// S_TOWER: high up in Vice Point
	{ 4, 3.0f, 0.7f, T_PLASTER, T_TRIM_CREAM, T_PLASTER, T_PLASTER, T_TILE_AQUA, T_LIBRARY, T_MARBLE_WHITE, T_CARPET_CREAM, T_MARBLE_WHITE, T_TILE_AQUA,
		T_CEILING_CLEAN, T_WHITE, T_WHITE, T_DOOR_WHITE, T_PANE_BLUE, T_PALE_WOOD, T_MARBLE_ROSE, P_SOFA_WHITE, P_CHAIR_BEIGE, P_COFFEE_GLASS, P_TV_STAND, P_BED_MODERN, P_TABLE_BAR,
		LIGHT_SHADE, T_RUG_PERSIAN, T_ART_LADY, 0xFFF2DC },
	// S_OFFICE: downtown, money and glass
	{ 5, 3.2f, 0.6f, T_WHITE, T_CORK, T_WHITE, T_WHITE, T_MARBLE_BLACK, T_PANEL_DARK, T_CARPET_DARK, T_CARPET_DARK, T_MARBLE_BLACK, T_MARBLE_WHITE,
		T_CEILING_CLEAN, T_CHROME, T_CHROME, T_DOOR_BROWN, T_PANE_TALL, T_WALNUT, T_MARBLE_BLACK, P_SOFA_LEATHER, P_CHAIR_LEATHER, P_COFFEE_GLASS, P_TV_BOARD, P_BED_MODERN, P_TABLE_BAR,
		LIGHT_SHADE, T_RUG_BLOCKS, T_ART_BLOCKS, 0xF0F4FF },
	// S_VILLA
	{ 5, 3.0f, 0.7f, T_CREAM, T_TRIM_CREAM, T_CREAM, T_CREAM, T_TILE_AQUA, T_PANEL_ORANGE, T_TERRACOTTA, T_CARPET_CREAM, T_TERRACOTTA, T_TILE_AQUA,
		T_CEILING_CLEAN, T_WHITE, T_WHITE, T_DOOR_WHITE, T_PANE_VILLA, T_CUPBOARD, T_MARBLE_ROSE, P_SOFA_BEIGE, P_CHAIR_BEIGE, P_COFFEE_ROUND, P_TV_BOARD, P_BED_TEAK, P_TABLE_WOOD,
		LIGHT_FAN, T_RUG_PERSIAN, -1, 0xFFE8BE },
	// S_VILLA_SUN
	{ 5, 3.0f, 0.7f, T_TRIM_GREEN, T_BANK_BLUE, T_TRIM_GREEN, T_PLASTER, T_TILE_GREEN, T_CHEVRON, T_MARBLE_WHITE, T_PARQUET, T_CHECK_GREEN, T_TILE_GREEN,
		T_CEILING_CLEAN, T_WHITE, T_WHITE, T_DOOR_WHITE, T_PANE_VILLA, T_PALE_WOOD, T_MARBLE_BLACK, P_SOFA_WHITE, P_CHAIR_WING, P_COFFEE_ROUND, P_TV_STAND, P_BED_MODERN, P_TABLE_BAR,
		LIGHT_FAN, T_RUG_RED, T_ART_LADY, 0xFFF0CC },
	// S_COLONIAL: Starfish Island
	{ 5, 3.6f, 0.7f, T_BANK_DADO, T_BANK_GREEN, T_BANK_DADO, T_CREAM, T_MARBLE_ROSE, T_PANEL_ORANGE, T_PARQUET, T_CARPET_CREAM, T_MARBLE_ROSE, T_MARBLE_ROSE,
		T_CEILING_FINE, T_WHITE, T_WHITE, T_DOOR_BROWN, T_PANE_MANSION, T_SAPELE, T_MARBLE_ROSE, P_SOFA_CLUB, P_CHAIR_WING, P_COFFEE_ROUND, P_TV_BOARD, P_BED_TEAK, P_TABLE_WOOD,
		LIGHT_CHANDELIER, T_RUG_PERSIAN, -1, 0xFFE6BA },
	// S_MANSION
	{ 5, 3.8f, 0.7f, T_LIBRARY, T_DAMASK, T_STUCCO, T_CREAM, T_MARBLE_WHITE, T_PANEL_DARK, T_CARPET_RED, T_CARPET_RED, T_MARBLE_HALL, T_MARBLE_WHITE,
		T_CEILING_FINE, T_WHITE, T_WALNUT, T_DOOR_BROWN, T_PANE_MANSION, T_WALNUT, T_MARBLE_BLACK, P_SOFA_LONG, P_CHAIR_BEIGE, P_COFFEE_ROUND, P_TV_RED, P_BED_TEAK, P_TABLE_WOOD,
		LIGHT_CHANDELIER, T_RUG_PERSIAN, -1, 0xFFE2AC },
	// S_ENGLISH: brick outside, wood inside
	{ 5, 3.2f, 0.8f, T_PANEL_ORANGE, T_DAMASK, T_PANEL_DARK, T_BANK_GREEN, T_TILE_GREY, T_PANEL_DARK, T_PARQUET_RED, T_CARPET_RED, T_CHECK_BLACK, T_CHECK_BLACK,
		T_CEILING, T_WALNUT, T_WALNUT, T_DOOR_BROWN, T_PANE_MANSION, T_SAPELE, T_MARBLE_BLACK, P_SOFA_CLUB, P_CHAIR_WING, P_COFFEE_RED, P_TV_BOARD, P_BED_TEAK, P_TABLE_WOOD,
		LIGHT_CHANDELIER, T_RUG_PERSIAN, -1, 0xFFDCA4 },
	// S_BARON: black and gold, somebody has too much money
	{ 5, 3.6f, 0.7f, T_GOTHIC, T_GOTHIC, T_MARBLE_BLACK, T_MARBLE_WHITE, T_MARBLE_BLACK, T_LIBRARY, T_CARPET_RED, T_CARPET_RED, T_MARBLE_BLACK, T_MARBLE_WHITE,
		T_CEILING_FINE, T_WALNUT, T_WALNUT, T_DOOR_BROWN, T_PANE_MANSION, T_WALNUT, T_MARBLE_BLACK, P_SOFA_LEATHER, P_CHAIR_LEATHER, P_COFFEE_RED, P_TV_RED, P_BED_MODERN, P_TABLE_BAR,
		LIGHT_CHANDELIER, T_RUG_RED, -1, 0xFFDEA0 },

	// S_INSURANCE: grey carpet and white desks
	{ 3, 3.2f, 0.8f, T_PLASTER, T_PLASTER, T_PLASTER, T_CREAM, T_TILE_WHITE, T_PLASTER, T_OFFICE_CARPET, T_CARPET_GREY, T_LINO, T_TILE_GREY,
		T_CEILING_TILES, T_WHITE, T_WHITE, T_DOOR_WHITE, T_PANE_TALL, T_CABINET, T_CHROME, P_SOFA_BLACK, P_CHAIR_OFFICE, P_COFFEE_RED, P_TV_STAND, P_DESK_WHITE, P_TABLE_CHECK,
		LIGHT_STRIP, -1, T_ART_BLOCKS, 0xF0F4FF, TRADE_DESKS, "Insurance office" },
	// S_LAWYERS: wood and leather
	{ 5, 3.2f, 0.8f, T_BANK_DADO, T_PANEL_ORANGE, T_PANEL_DARK, T_CREAM, T_MARBLE_ROSE, T_PANEL_DARK, T_CARPET_RED, T_CARPET_RED, T_MARBLE_HALL, T_MARBLE_WHITE,
		T_CEILING_CLEAN, T_WALNUT, T_WALNUT, T_DOOR_BROWN, T_PANE_TALL, T_SAPELE, T_MARBLE_BLACK, P_SOFA_LEATHER, P_CHAIR_LEATHER, P_COFFEE_RED, P_TV_STAND, P_DESK, P_TABLE_WOOD,
		LIGHT_STRIP, T_RUG_PERSIAN, -1, 0xFFE8C4, TRADE_DESKS, "Law office" },
	// S_BROKERS: black, chrome and screens
	{ 4, 3.2f, 0.8f, T_WHITE, T_CORK, T_MARBLE_BLACK, T_CREAM, T_TILE_SUBWAY, T_CORK, T_CARPET_DARK, T_CARPET_DARK, T_MARBLE_BLACK, T_MARBLE_BLACK,
		T_CEILING_TILES, T_CHROME, T_CHROME, T_DOOR_BROWN, T_PANE_TALL, T_WALNUT, T_MARBLE_BLACK, P_SOFA_WHITE, P_CHAIR_TUBE, P_COFFEE_GLASS, P_TV_STAND, P_DESK_WHITE, P_TABLE_CHECK,
		LIGHT_STRIP, -1, T_ART_BLOCKS, 0xF0F4FF, TRADE_SCREENS, "Brokers" },
	// S_ACCOUNTS: green carpet, old wood
	{ 3, 3.2f, 0.8f, T_BANK_GREEN, T_BANK_GREEN, T_BANK_DADO, T_CREAM, T_TILE_WHITE, T_LIBRARY, T_OFFICE_GREEN, T_OFFICE_GREEN, T_PARQUET, T_TILE_GREY,
		T_CEILING, T_WOOD, T_WOOD, T_DOOR_BROWN, T_PANE_TALL, T_CABINET, T_CHROME, P_SOFA_CLUB, P_CHAIR_OFFICE, P_COFFEE_RED, P_TV_STAND, P_DESK_PAPERS, P_TABLE_CHECK,
		LIGHT_STRIP, -1, T_ART_LADY, 0xFFF4DC, TRADE_DESKS, "Accountants" },
	// S_TRAVEL: blue and white
	{ 4, 3.2f, 0.8f, T_BANK_BLUE, T_PLASTER, T_TRIM_BLUE, T_CREAM, T_TILE_AQUA, T_BANK_BLUE, T_CARPET_BLUE, T_CARPET_BLUE, T_CHECK_BLACK, T_TILE_BLUE,
		T_CEILING_TILES, T_WHITE, T_WHITE, T_DOOR_WHITE, T_PANE_BLUE, T_CABINET, T_CHROME, P_SOFA_ORANGE, P_CHAIR_TUBE, P_COFFEE_ROUND, P_TV_STAND, P_DESK_WHITE, P_TABLE_CHECK,
		LIGHT_STRIP, -1, T_ART_BEACH, 0xF8FAFF, TRADE_DESKS, "Travel agency" },
	// S_COUNCIL: a public office gone grey
	{ 2, 3.2f, 0.8f, T_SHOP_WALL, T_PLASTER_ROUGH, T_SHOP_WALL, T_CREAM, T_TILE_GREEN, T_PANEL_MAPLE, T_LINO, T_LINO, T_LINO, T_OLD_TILES,
		T_CEILING_TILES, T_PLASTER, T_WALNUT, T_DOOR_WHITE, T_PANE_TALL, T_CABINET, T_CHROME, P_BENCH, P_CHAIR_OFFICE, P_COFFEE_RED, P_TV_STAND, P_DESK_PAPERS, P_TABLE_CHECK,
		LIGHT_STRIP, -1, T_ART_CLOTH, 0xE8F4E0, TRADE_DESKS, "Permit office" },
	// S_MARINE: white wood by the water
	{ 4, 3.2f, 0.8f, T_TRIM_CREAM, T_TRIM_CREAM, T_CREAM, T_CREAM, T_TILE_AQUA, T_PANEL_MAPLE, T_PARQUET, T_CARPET_CREAM, T_PARQUET, T_TILE_AQUA,
		T_CEILING_CLEAN, T_WOOD, T_WOOD, T_DOOR_BROWN, T_PANE_TALL, T_CABINET, T_CHROME, P_SOFA_BEIGE, P_CHAIR_BEIGE, P_COFFEE_ROUND, P_TV_STAND, P_DESK, P_TABLE_WOOD,
		LIGHT_STRIP, -1, T_ART_BEACH, 0xFFF2DC, TRADE_DESKS, "Boat brokers" },
	// S_STORAGE: racks to the roof
	{ 2, 4.6f, 2.9f, T_WARE_CONCRETE, T_SHOP_WALL, T_WARE_CONCRETE, T_SHOP_WALL, T_TILE_WHITE, T_PLASTER, T_DUSTY_FLOOR, T_LINO, T_CONCRETE, T_OLD_TILES,
		T_METAL_WHITE, T_METAL, -1, T_DOOR_OLD, T_PANE_OLD, T_CABINET, T_CHROME, P_SOFA_BLACK, P_CHAIR_OFFICE, P_COFFEE_RED, P_TV_STAND, P_DESK_WHITE, P_TABLE_CHECK,
		LIGHT_STRIP, -1, T_ART_BLOCKS, 0xE8F0FF, TRADE_STORAGE, "Warehouse" },
	// S_STORAGE_BLUE: blue steel
	{ 2, 4.6f, 2.9f, T_WARE_METAL, T_PLASTER_ROUGH, T_WARE_METAL, T_PLASTER_ROUGH, T_TILE_GREY, T_PLASTER, T_DUSTY_FLOOR, T_LINO, T_CONCRETE, T_OLD_TILES,
		T_CORRUGATED, T_METAL, -1, T_DOOR_WHITE, T_PANE_OLD, T_CABINET, T_CHROME, P_SOFA_BLACK, P_CHAIR_OFFICE, P_COFFEE_RED, P_TV_STAND, P_DESK_WHITE, P_TABLE_CHECK,
		LIGHT_STRIP, -1, T_ART_BLOCKS, 0xE0ECFF, TRADE_STORAGE, "Warehouse" },
	// S_FREIGHT: crates and barrels
	{ 2, 4.8f, 3.0f, T_WARE_BLUE, T_GREY_DAMP, T_WARE_BLUE, T_GREY_DAMP, T_TILE_GREY, T_PLASTER, T_FILTHY, T_FLOORBOARDS, T_CONCRETE, T_CONCRETE,
		T_CORRUGATED, T_WOOD, -1, T_DOOR_OLD, T_PANE_BARS, T_CABINET, T_CHROME, P_SOFA_BLACK, P_CHAIR_OFFICE, P_COFFEE_RED, P_TV_STAND, P_DESK_PAPERS, P_TABLE_CHECK,
		LIGHT_STRIP, -1, T_ART_BLOCKS, 0xFFE8C0, TRADE_FREIGHT, "Freight depot" },
	// S_CIGARS: brick, planks and long tables
	{ 2, 3.8f, 2.2f, T_BRICK_RED, T_PANEL_MAPLE, T_BRICK_RED, T_CREAM, T_TILE_WHITE, T_PANEL_MAPLE, T_FLOORBOARDS, T_FLOORBOARDS, T_FLOORBOARDS, T_OLD_TILES,
		T_BOARDS, T_WOOD, -1, T_DOOR_BROWN, T_PANE_HAVANA, T_CABINET, T_CHROME, P_SOFA_BLACK, P_CHAIR_OFFICE, P_COFFEE_RED, P_TV_STAND, P_DESK_PAPERS, P_TABLE_CHECK,
		LIGHT_STRIP, -1, T_ART_LADY, 0xFFD8A0, TRADE_CIGARS, "Cigar factory" },
	// S_PRINTERS: green presses
	{ 2, 3.8f, 2.2f, T_PRINT_WALL, T_PRINT_WALL, T_PRINT_WALL, T_CREAM, T_TILE_WHITE, T_PLASTER, T_DUSTY_FLOOR, T_LINO, T_CONCRETE, T_OLD_TILES,
		T_CEILING, T_WOOD, -1, T_DOOR_OLD, T_PANE_OLD, T_CABINET, T_CHROME, P_SOFA_BLACK, P_CHAIR_OFFICE, P_COFFEE_RED, P_TV_STAND, P_DESK_PAPERS, P_TABLE_CHECK,
		LIGHT_STRIP, -1, T_ART_BLOCKS, 0xFFF4DC, TRADE_PRINTING, "Print shop" },
	// S_REPAIRS: oil on the floor
	{ 2, 3.8f, 2.2f, T_BRICK_GREY, T_PLASTER_ROUGH, T_BRICK_GREY, T_PLASTER_ROUGH, T_TILE_GREY, T_PLASTER, T_FILTHY, T_LINO, T_CONCRETE, T_OLD_TILES,
		T_METAL_WHITE, T_METAL, -1, T_DOOR_OLD, T_PANE_OLD, T_CABINET, T_CHROME, P_SOFA_BLACK, P_CHAIR_OFFICE, P_COFFEE_RED, P_TV_STAND, P_DESK_WHITE, P_TABLE_CHECK,
		LIGHT_STRIP, -1, T_ART_BLOCKS, 0xF0F0E8, TRADE_REPAIRS, "Repair shop" },
	// S_CLOTHES: teal, pink and a mirror
	{ 4, 3.3f, 0.6f, T_PLASTER, T_PLASTER, T_PLASTER_ROUGH, T_CREAM, T_TILE_WHITE, T_PLASTER, T_MARBLE_WHITE, T_CARPET_GREY, T_CONCRETE, T_TILE_GREY,
		T_CEILING_TILES, T_WHITE, T_WHITE, T_DOOR_WHITE, T_PANE_TALL, T_PALE_WOOD, T_MARBLE_ROSE, P_SOFA_ORANGE, P_CHAIR_OFFICE, P_COFFEE_RED, P_TV_STAND, P_DESK_WHITE, P_TABLE_CHECK,
		LIGHT_STRIP, -1, T_ART_BLOCKS, 0xFFF4E8, TRADE_CLOTHES, "Clothes shop" },
	// S_SHOES: wood and grey carpet
	{ 3, 3.3f, 0.6f, T_CREAM, T_PLASTER, T_PLASTER_ROUGH, T_CREAM, T_TILE_WHITE, T_PLASTER, T_CARPET_GREY, T_CARPET_GREY, T_CONCRETE, T_TILE_GREY,
		T_CEILING_TILES, T_WHITE, T_WHITE, T_DOOR_WHITE, T_PANE_TALL, T_WALNUT, T_WALNUT, P_SOFA_ORANGE, P_CHAIR_OFFICE, P_COFFEE_RED, P_TV_STAND, P_DESK_WHITE, P_TABLE_CHECK,
		LIGHT_STRIP, -1, T_ART_BLOCKS, 0xFFF0D8, TRADE_SHOES, "Shoe shop" },
	// S_TOOLS: boxes and tools
	{ 2, 3.3f, 0.6f, T_BRICK_GREY, T_PLASTER, T_PLASTER_ROUGH, T_CREAM, T_TILE_WHITE, T_PLASTER, T_CONCRETE, T_CARPET_GREY, T_CONCRETE, T_TILE_GREY,
		T_METAL_WHITE, T_WHITE, T_WHITE, T_DOOR_WHITE, T_PANE_TALL, T_METAL, T_WOOD, P_SOFA_BLACK, P_CHAIR_OFFICE, P_COFFEE_RED, P_TV_STAND, P_DESK_WHITE, P_TABLE_CHECK,
		LIGHT_STRIP, -1, T_ART_BLOCKS, 0xF0F4FF, TRADE_TOOLS, "Hardware shop" },
	// S_BIKES: black walls, chrome
	{ 2, 3.3f, 0.6f, T_CORK, T_PLASTER, T_PLASTER_ROUGH, T_CREAM, T_TILE_WHITE, T_PLASTER, T_CHECK_BLACK, T_CARPET_GREY, T_CONCRETE, T_TILE_GREY,
		T_CEILING, T_WHITE, T_WHITE, T_DOOR_WHITE, T_PANE_TALL, T_METAL, T_MARBLE_BLACK, P_SOFA_BLACK, P_CHAIR_OFFICE, P_COFFEE_RED, P_TV_STAND, P_DESK_WHITE, P_TABLE_CHECK,
		LIGHT_STRIP, -1, T_ART_BLOCKS, 0xFFE8D0, TRADE_BIKES, "Biker shop" },
	// S_RECORDS: pink dots on the wall
	{ 3, 3.3f, 0.6f, T_CIRCLES, T_PLASTER, T_PLASTER_ROUGH, T_CREAM, T_TILE_WHITE, T_PLASTER, T_CHECK_BLACK, T_CARPET_GREY, T_CONCRETE, T_TILE_GREY,
		T_CEILING_TILES, T_WHITE, T_WHITE, T_DOOR_WHITE, T_PANE_TALL, T_CIRCLES, T_WHITE, P_SOFA_BLACK, P_CHAIR_OFFICE, P_COFFEE_RED, P_TV_STAND, P_DESK_WHITE, P_TABLE_CHECK,
		LIGHT_STRIP, -1, T_ART_BLOCKS, 0xF8F4FF, TRADE_RECORDS, "Record shop" },
	// S_BOOKS: quiet
	{ 4, 3.3f, 0.6f, T_CREAM, T_PLASTER, T_PLASTER_ROUGH, T_CREAM, T_TILE_WHITE, T_PLASTER, T_PARQUET, T_CARPET_GREY, T_CONCRETE, T_TILE_GREY,
		T_CEILING_CLEAN, T_WHITE, T_WHITE, T_DOOR_WHITE, T_PANE_TALL, T_SAPELE, T_SAPELE, P_SOFA_CLUB, P_CHAIR_WING, P_COFFEE_RED, P_TV_STAND, P_DESK_WHITE, P_TABLE_CHECK,
		LIGHT_SHADE, -1, T_ART_BLOCKS, 0xFFE8C4, TRADE_BOOKS, "Book shop" },
	// S_DRUGS: white light
	{ 3, 3.3f, 0.6f, T_SHOP_WALL, T_PLASTER, T_PLASTER_ROUGH, T_CREAM, T_TILE_WHITE, T_PLASTER, T_SHOP_TILE, T_CARPET_GREY, T_CONCRETE, T_TILE_GREY,
		T_CEILING_TILES, T_WHITE, T_WHITE, T_DOOR_WHITE, T_PANE_TALL, T_WHITE, T_CHROME, P_SOFA_BLACK, P_CHAIR_OFFICE, P_COFFEE_RED, P_TV_STAND, P_DESK_WHITE, P_TABLE_CHECK,
		LIGHT_STRIP, -1, T_ART_BLOCKS, 0xF0F4FF, TRADE_DRUGS, "Drug store" },
	// S_FOOD: a corner shop
	{ 2, 3.3f, 0.6f, T_PLASTER_ROUGH, T_PLASTER, T_PLASTER_ROUGH, T_CREAM, T_TILE_WHITE, T_PLASTER, T_LINO, T_CARPET_GREY, T_CONCRETE, T_TILE_GREY,
		T_CEILING, T_WHITE, T_WHITE, T_DOOR_WHITE, T_PANE_TALL, T_WOOD, T_CHROME, P_SOFA_BLACK, P_CHAIR_OFFICE, P_COFFEE_RED, P_TV_STAND, P_DESK_WHITE, P_TABLE_CHECK,
		LIGHT_STRIP, -1, T_ART_BLOCKS, 0xF4F4E4, TRADE_FOOD, "Corner shop" },
	// S_TVS: screens on every wall
	{ 4, 3.3f, 0.6f, T_WHITE, T_PLASTER, T_PLASTER_ROUGH, T_CREAM, T_TILE_WHITE, T_PLASTER, T_CARPET_DARK, T_CARPET_GREY, T_CONCRETE, T_TILE_GREY,
		T_CEILING_TILES, T_WHITE, T_WHITE, T_DOOR_WHITE, T_PANE_TALL, T_MARBLE_BLACK, T_CHROME, P_SOFA_BLACK, P_CHAIR_OFFICE, P_COFFEE_RED, P_TV_STAND, P_DESK_WHITE, P_TABLE_CHECK,
		LIGHT_STRIP, -1, T_ART_BLOCKS, 0xE4ECFF, TRADE_TVS, "TV and hi-fi shop" },
	// S_JEWELS: gold and black marble
	{ 5, 3.3f, 0.6f, T_BANK_DADO, T_PLASTER, T_PLASTER_ROUGH, T_CREAM, T_TILE_WHITE, T_PANEL_DARK, T_CARPET_GOLD, T_CARPET_GREY, T_CONCRETE, T_TILE_GREY,
		T_CEILING_FINE, T_WHITE, T_WHITE, T_DOOR_WHITE, T_PANE_TALL, T_WALNUT, T_MARBLE_BLACK, P_SOFA_LEATHER, P_CHAIR_OFFICE, P_COFFEE_RED, P_TV_STAND, P_DESK_WHITE, P_TABLE_CHECK,
		LIGHT_CHANDELIER, -1, T_ART_BLOCKS, 0xFFE8BC, TRADE_JEWELS, "Jeweller" },
	// S_CAFE: green tiles and coffee
	{ 3, 3.3f, 0.6f, T_CREAM, T_PLASTER, T_PLASTER_ROUGH, T_CREAM, T_TILE_WHITE, T_PLASTER, T_CAFE_TILE, T_CARPET_GREY, T_CONCRETE, T_TILE_GREY,
		T_CEILING_CLEAN, T_WHITE, T_WHITE, T_DOOR_WHITE, T_PANE_TALL, T_PALE_WOOD, T_MARBLE_ROSE, P_SOFA_BLACK, P_CHAIR_OFFICE, P_COFFEE_RED, P_TV_STAND, P_DESK_WHITE, P_TABLE_CHECK,
		LIGHT_FAN, -1, T_ART_BLOCKS, 0xFFE8C8, TRADE_CAFE, "Coffee shop" },
	// S_DINER: chequered floor
	{ 3, 3.3f, 0.6f, T_TILE_SUBWAY, T_PLASTER, T_PLASTER_ROUGH, T_CREAM, T_TILE_WHITE, T_PLASTER, T_CHECK_BLACK, T_CARPET_GREY, T_CONCRETE, T_TILE_GREY,
		T_CEILING, T_WHITE, T_WHITE, T_DOOR_WHITE, T_PANE_TALL, T_CHROME, T_MARBLE_ROSE, P_SOFA_BLACK, P_CHAIR_OFFICE, P_COFFEE_RED, P_TV_STAND, P_DESK_WHITE, P_TABLE_CHECK,
		LIGHT_FAN, -1, T_ART_BLOCKS, 0xFFF0DC, TRADE_DINER, "Diner" },
	// S_BAR_GRILL: dark wood
	{ 4, 3.3f, 0.6f, T_PANEL_ORANGE, T_PLASTER, T_PLASTER_ROUGH, T_CREAM, T_TILE_WHITE, T_PLASTER, T_PARQUET_RED, T_CARPET_GREY, T_CONCRETE, T_TILE_GREY,
		T_CEILING, T_WALNUT, T_WALNUT, T_DOOR_WHITE, T_PANE_TALL, T_SAPELE, T_MARBLE_BLACK, P_SOFA_BLACK, P_CHAIR_OFFICE, P_COFFEE_RED, P_TV_STAND, P_DESK_WHITE, P_TABLE_CHECK,
		LIGHT_SHADE, -1, T_ART_BLOCKS, 0xFFD8A4, TRADE_DINER, "Bar and grill" },
};

struct Home {
	int style, plan;
	bool mirror;
	float size;               // of the floor plan
	int seed;                 // where the furniture ends up
	int front;                // the front door from inside
	uint32 views;             // the windows with something to see outside, one bit each
	uint32 living, bed;       // paint on the walls, the colours of the house outside, 0 none
};

// ------------------------------------------------------------- putting the furniture in

#define HOME_THINGS 220
#define HOME_BLOCKS 260
#define HOME_SOLID 150
#define HOME_LAMPS 40
#define HOME_TAKEN 260
#define HOME_HUNG 60
#define WALK_CELL 0.15f
#define WALK_CELLS 230
#define WALK_ROOM 0.30f       // m, half as wide as you are

struct FloorRect {
	float x0, y0, x1, y1;
};

static struct HomeWork {
	const HomeStyle *style;
	RoomDef rooms[PLAN_ROOMS];
	int kinds[PLAN_ROOMS];
	GapDef gaps[PLAN_GAPS];
	LampDef lamps[HOME_LAMPS];
	ThingDef things[HOME_THINGS];
	BlockDef blocks[HOME_BLOCKS];
	BoxDef solid[HOME_SOLID];
	FloorRect taken[HOME_TAKEN];
	float takenTall[HOME_TAKEN];
	FloorRect hung[HOME_HUNG]; // pictures
	int numRooms, numGaps, numLamps, numThings, numBlocks, numSolid, numTaken, numHung;
	uint32 random;
	CVector in;
	RoomPlan plan;
	uint8 cells[WALK_CELLS][WALK_CELLS];
	int stack[WALK_CELLS * WALK_CELLS];
} home;

static float
HomeRandom(void)              // 0 to 1, the same ones every time for a home
{
	home.random = home.random * 1103515245u + 12345u;
	return ((home.random >> 16) & 0x7FFF) / 32768.0f;
}

static FloorRect
Inner(const RoomDef &room)
{
	FloorRect r = { room.x0 + WALL_HALF, room.y0 + WALL_HALF, room.x1 - WALL_HALF, room.y1 - WALL_HALF };
	return r;
}

static bool
Overlap(const FloorRect &a, const FloorRect &b, float gap)
{
	return a.x0 < b.x1 + gap && b.x0 < a.x1 + gap && a.y0 < b.y1 + gap && b.y0 < a.y1 + gap;
}

static bool
Passage(const GapDef &gap)
{
	return gap.kind == GAP_DOORWAY || gap.kind == GAP_OPEN || gap.kind == GAP_FRONT;
}

// the ground in front of and behind a door
static FloorRect
DoorGround(const GapDef &gap, float deep, float extra)
{
	float w = gap.width * 0.5f + extra;
	FloorRect r = { gap.x - w, gap.y - deep, gap.x + w, gap.y + deep };
	if (!gap.alongX) {
		r.x0 = gap.x - deep;
		r.x1 = gap.x + deep;
		r.y0 = gap.y - w;
		r.y1 = gap.y + w;
	}
	return r;
}

// Can you still get from the front door to every other door, with this thing in as well?
static bool
Walkable(const FloorRect *extra)
{
	float ox = 1000.0f, oy = 1000.0f;
	for (int i = 0; i < home.numRooms; i++) {
		ox = Min(ox, home.rooms[i].x0);
		oy = Min(oy, home.rooms[i].y0);
	}
	memset(home.cells, 1, sizeof(home.cells));
	#define CELL_OF(v, o) Clamp((int)(((v) - (o)) / WALK_CELL + 0.5f), 0, WALK_CELLS - 1)
	#define FILL(r, grow, what) { \
		int i0 = CELL_OF((r).x0 - (grow) + 0.001f, ox), i1 = CELL_OF((r).x1 + (grow) - 0.001f, ox); \
		int j0 = CELL_OF((r).y0 - (grow) + 0.001f, oy), j1 = CELL_OF((r).y1 + (grow) - 0.001f, oy); \
		for (int fi = i0; fi <= i1; fi++) for (int fj = j0; fj <= j1; fj++) home.cells[fi][fj] = what; }
	for (int i = 0; i < home.numRooms; i++) {
		FloorRect r = Inner(home.rooms[i]);
		FILL(r, -WALK_ROOM, 0);
	}
	for (int i = 0; i < home.numGaps; i++)
		if (Passage(home.gaps[i]) && home.gaps[i].kind != GAP_FRONT) {
			FloorRect r = DoorGround(home.gaps[i], WALL_HALF + WALK_ROOM + 0.1f, -WALK_ROOM);
			FILL(r, 0.0f, 0);
		}
	for (int i = 0; i < home.numSolid; i++)
		if (home.solid[i].lo.z < 1.7f) {
			FloorRect r = { home.solid[i].lo.x, home.solid[i].lo.y, home.solid[i].hi.x, home.solid[i].hi.y };
			FILL(r, WALK_ROOM - 0.05f, 1);
		}
	if (extra)
		FILL(*extra, WALK_ROOM - 0.05f, 1);
	int n = 0;
	int i = CELL_OF(home.in.x, ox), j = CELL_OF(home.in.y, oy);
	if (home.cells[i][j])
		return false;
	home.cells[i][j] = 2;
	home.stack[n++] = i * WALK_CELLS + j;
	while (n) {
		int at = home.stack[--n];
		for (int k = 0; k < 4; k++) {
			int a = at / WALK_CELLS + (k == 0) - (k == 1), b = at % WALK_CELLS + (k == 2) - (k == 3);
			if (a < 0 || b < 0 || a >= WALK_CELLS || b >= WALK_CELLS || home.cells[a][b])
				continue;
			home.cells[a][b] = 2;
			home.stack[n++] = a * WALK_CELLS + b;
		}
	}
	for (int k = 0; k < home.numGaps; k++) {
		const GapDef &gap = home.gaps[k];
		if (!Passage(gap) || gap.kind == GAP_FRONT)
			continue;
		for (int side = -1; side <= 1; side += 2) {
			float d = side * 0.55f;
			if (home.cells[CELL_OF(gap.x + (gap.alongX ? 0.0f : d), ox)][CELL_OF(gap.y + (gap.alongX ? d : 0.0f), oy)] != 2)
				return false;
		}
	}
	// and at work something more than the doorway of every room
	for (int k = 0; k < home.numRooms && home.style->trade; k++) {
		int floor = 0;
		for (int a = CELL_OF(home.rooms[k].x0, ox); a <= CELL_OF(home.rooms[k].x1, ox); a++)
			for (int b = CELL_OF(home.rooms[k].y0, oy); b <= CELL_OF(home.rooms[k].y1, oy); b++)
				floor += home.cells[a][b] == 2;
		if (floor * WALK_CELL * WALK_CELL < 1.4f)
			return false;
	}
	return true;
}

static void
Take(const FloorRect &r, float tall)
{
	if (home.numTaken < HOME_TAKEN) {
		home.takenTall[home.numTaken] = tall;
		home.taken[home.numTaken++] = r;
	}
}

static void
Solid(const FloorRect &r, float low, float high)
{
	if (home.numSolid < HOME_SOLID) {
		home.solid[home.numSolid].lo = CVector(r.x0, r.y0, low);
		home.solid[home.numSolid++].hi = CVector(r.x1, r.y1, high);
	}
}

static bool
FreeGround(const RoomDef &room, const FloorRect &r, float gap)
{
	FloorRect in = Inner(room);
	if (r.x0 < in.x0 - 0.01f || r.y0 < in.y0 - 0.01f || r.x1 > in.x1 + 0.01f || r.y1 > in.y1 + 0.01f)
		return false;
	for (int i = 0; i < home.numTaken; i++)
		if (Overlap(r, home.taken[i], gap))
			return false;
	return true;
}

// side of a room: 0 and 1 the walls along x, low and high, 2 and 3 those along y
static const float sideFaces[4] = { 90.0f, 270.0f, 0.0f, 180.0f };

static float
SideLength(const RoomDef &room, int side)
{
	return (side < 2 ? room.x1 - room.x0 : room.y1 - room.y0) - 2.0f * WALL_HALF;
}

// from u0 to u1 along a wall and from v0 to v1 into the room
static FloorRect
AtWall(const RoomDef &room, int side, float u0, float u1, float v0, float v1)
{
	FloorRect in = Inner(room), r;
	switch (side) {
	case 0: r.x0 = in.x0 + u0; r.x1 = in.x0 + u1; r.y0 = in.y0 + v0; r.y1 = in.y0 + v1; break;
	case 1: r.x0 = in.x0 + u0; r.x1 = in.x0 + u1; r.y0 = in.y1 - v1; r.y1 = in.y1 - v0; break;
	case 2: r.y0 = in.y0 + u0; r.y1 = in.y0 + u1; r.x0 = in.x0 + v0; r.x1 = in.x0 + v1; break;
	default: r.y0 = in.y0 + u0; r.y1 = in.y0 + u1; r.x0 = in.x1 - v1; r.x1 = in.x1 - v0; break;
	}
	return r;
}

// is there a gap of that sort in this stretch of wall?
static bool
GapInWall(const RoomDef &room, int side, float u0, float u1, bool windows)
{
	float line = side == 0 ? room.y0 : side == 1 ? room.y1 : side == 2 ? room.x0 : room.x1;
	float base = (side < 2 ? room.x0 : room.y0) + WALL_HALF;
	for (int i = 0; i < home.numGaps; i++) {
		const GapDef &gap = home.gaps[i];
		if (gap.alongX != (side < 2) || Abs((side < 2 ? gap.y : gap.x) - line) > 0.1f || (gap.kind >= GAP_WINDOW) != windows)
			continue;
		float s = (side < 2 ? gap.x : gap.y) - base, w = gap.width * 0.5f + 0.1f;
		if (s + w > u0 && s - w < u1)
			return true;
	}
	return false;
}

static void AddBlockAt(const FloorRect &r, float low, float high, int tex, int top, uint32 tint);

static void
AddThingAt(int piece, float x, float y, float z, float faces, float size, uint32 tint)
{
	const Piece &p = pieces[piece];
	if (home.numThings >= HOME_THINGS)
		return;
	ThingDef &t = home.things[home.numThings++];
	t.model = p.model;
	t.lo = p.lo;
	t.hi = p.hi;
	t.x = x;
	t.y = y;
	t.z = z;
	t.turn = faces - p.faces;
	t.size = size;
	t.flags = p.flags;
	t.tint = tint;
	if (piece == P_CHEST) {
		// it comes out of a corner, one side of it was never made
		bool turned = Abs(Sin(DEGTORAD(faces))) < 0.5f;
		float w = p.across * size * 0.5f - 0.015f, d = p.deep * size * 0.5f - 0.03f;
		FloorRect r = { x - (turned ? d : w), y - (turned ? w : d), x + (turned ? d : w), y + (turned ? w : d) };
		AddBlockAt(r, z + 0.01f, z + p.tall * size - 0.02f, T_WALNUT, T_WALNUT, tint);
	} else if (piece == P_FAN) // the blades are a model of their own
		AddThingAt(P_FAN_BODY, x, y, z - 0.14f * size, faces, size, tint);
}

static void
AddBlockAt(const FloorRect &r, float low, float high, int tex, int top, uint32 tint)
{
	if (home.numBlocks >= HOME_BLOCKS || r.x1 - r.x0 < 0.01f || r.y1 - r.y0 < 0.01f)
		return;
	BlockDef &b = home.blocks[home.numBlocks++];
	b.lo = CVector(r.x0, r.y0, low);
	b.hi = CVector(r.x1, r.y1, high);
	b.tex = tex;
	b.top = top;
	b.solid = false;
	b.tint = tint;
}

static void
AddLampAt(float x, float y, float z, float power, float reach)
{
	if (home.numLamps >= HOME_LAMPS)
		return;
	uint32 c = home.style->lamp;
	LampDef &l = home.lamps[home.numLamps++];
	l.x = x;
	l.y = y;
	l.z = z;
	l.r = ((c >> 16) & 0xFF) / 255.0f * power;
	l.g = ((c >> 8) & 0xFF) / 255.0f * power;
	l.b = (c & 0xFF) / 255.0f * power;
	l.reach = reach;
}

struct WallSpot {
	bool found;
	int side;
	float u;                  // middle, along the wall
	FloorRect rect;
};

enum { WANT_CORNER = 1, WANT_MIDDLE = 2, WANT_CLEAR = 4, NO_WINDOW = 8 };

// The best place along the walls for something so wide and deep. ahead: free ground wanted in front
// of it. where: next to that point if it is given.
static WallSpot
FindWall(const RoomDef &room, float across, float deep, float tall, float ahead, int want, int only, const CVector *where)
{
	WallSpot best[6];
	float scores[6];
	int n = 0;
	for (int side = 0; side < 4; side++) {
		if (only >= 0 && side != only)
			continue;
		float length = SideLength(room, side);
		if (length < across)
			continue;
		float jitter = HomeRandom() * 1.2f;
		int steps = (int)((length - across) / 0.1f) + 1;
		for (int k = 0; k <= steps; k++) {
			float u0 = Min(k * 0.1f, length - across), u1 = u0 + across;
			FloorRect r = AtWall(room, side, u0, u1, 0.02f, 0.02f + deep);
			if (GapInWall(room, side, u0, u1, false) || (want & NO_WINDOW || tall > Max(home.style->windowLow, 1.15f)) && GapInWall(room, side, u0, u1, true))
				continue;
			if (!FreeGround(room, r, 0.04f))
				continue;
			if (ahead > 0.0f) {
				FloorRect f = AtWall(room, side, u0 + 0.1f, u1 - 0.1f, deep, deep + ahead);
				if (!FreeGround(room, f, 0.0f))
					continue;
			}
			float middle = Abs((u0 + u1) * 0.5f - length * 0.5f), edge = Min(u0, length - u1), score = jitter;
			if (want & WANT_CORNER)
				score -= edge * 1.5f;
			if (want & WANT_MIDDLE)
				score -= middle * 0.8f;
			if (want & WANT_CLEAR)
				score += Min(length, 7.0f) * 0.3f + (GapInWall(room, side, 0.0f, length, false) ? 0.0f : 0.8f);
			if (where) {
				float dx = (r.x0 + r.x1) * 0.5f - where->x, dy = (r.y0 + r.y1) * 0.5f - where->y;
				score -= Sqrt(dx * dx + dy * dy) * 1.5f;
			}
			// keep the best few, one of them will leave room to walk
			if (n == 6 && scores[5] >= score)
				continue;
			int at = n < 6 ? n++ : 5;
			best[at].found = true;
			best[at].side = side;
			best[at].u = (u0 + u1) * 0.5f;
			best[at].rect = r;
			scores[at] = score;
			for (; at > 0 && scores[at - 1] < scores[at]; at--) {
				WallSpot w = best[at]; best[at] = best[at - 1]; best[at - 1] = w;
				float s = scores[at]; scores[at] = scores[at - 1]; scores[at - 1] = s;
			}
		}
	}
	for (int k = 0; k < n; k++)
		if (Walkable(&best[k].rect))
			return best[k];
	WallSpot none;
	none.found = false;
	none.side = 0;
	none.u = 0.0f;
	none.rect = Inner(room);
	return none;
}

// a model against a wall
static WallSpot
PutAtWall(const RoomDef &room, int piece, float size, float ahead, int want, int only, const CVector *where, uint32 tint)
{
	const Piece &p = pieces[piece];
	WallSpot spot = FindWall(room, p.across * size, p.deep * size, p.tall * size, ahead, want, only, where);
	if (spot.found) {
		AddThingAt(piece, (spot.rect.x0 + spot.rect.x1) * 0.5f, (spot.rect.y0 + spot.rect.y1) * 0.5f, 0.0f, sideFaces[spot.side], size, tint);
		Take(spot.rect, p.tall * size);
		Solid(spot.rect, 0.0f, p.tall * size);
	}
	return spot;
}

static FloorRect
Around(float x, float y, float w, float d)
{
	FloorRect r = { x - w * 0.5f, y - d * 0.5f, x + w * 0.5f, y + d * 0.5f };
	return r;
}

// a model on free ground; faces must be a multiple of 90, or the thing as wide as deep
static bool
PutAt(const RoomDef &room, int piece, float x, float y, float faces, float size, float gap, uint32 tint)
{
	const Piece &p = pieces[piece];
	bool turned = Abs(Sin(DEGTORAD(faces))) < 0.5f;
	FloorRect r = Around(x, y, (turned ? p.deep : p.across) * size, (turned ? p.across : p.deep) * size);
	if (!FreeGround(room, r, gap) || !Walkable(&r))
		return false;
	AddThingAt(piece, x, y, 0.0f, faces, size, tint);
	if (piece == P_TABLE_WOOD) // it has a foot and a top, but no leg
		AddBlockAt(Around(x, y, 0.08f, 0.08f), 0.08f, 0.72f * size, T_ROSEWOOD, T_ROSEWOOD, 0);
	Take(r, p.tall * size);
	Solid(r, 0.0f, p.tall * size);
	return true;
}

static void
Rug(float x, float y, float w, float d, int tex, uint32 tint)
{
	if (tex >= 0)
		AddBlockAt(Around(x, y, w, d), 0.0f, 0.012f, tex, tex, tint);
}

// Something on the wall: one of the paintings, or a picture of its own.
static void
Picture(const RoomDef &room, int side, float u, float low, int number)
{
	static const int paintings[] = { P_BATTLE, P_DESERT, P_NUDES, P_HARPOON };
	int art = home.style->art;
	float w = 1.1f, h = 0.8f, length = SideLength(room, side);
	int piece = paintings[number & 3];
	if (art < 0) {
		w = pieces[piece].across * 0.9f;
		h = pieces[piece].tall * 0.9f;
	} else if (art == T_ART_LADY)
		w = 0.8f;
	else if (art == T_ART_DECO)
		w = h = 1.0f;
	u = Clamp(u, w * 0.5f + 0.15f, length - w * 0.5f - 0.15f);
	if (u - w * 0.5f < 0.1f || GapInWall(room, side, u - w * 0.5f, u + w * 0.5f, true) || GapInWall(room, side, u - w * 0.5f, u + w * 0.5f, false))
		return;
	FloorRect r = AtWall(room, side, u - w * 0.5f, u + w * 0.5f, 0.0f, 0.03f);
	for (int i = 0; i < home.numTaken; i++)
		if (home.takenTall[i] > low - 0.05f && Overlap(r, home.taken[i], 0.0f))
			return;
	for (int i = 0; i < home.numHung; i++)
		if (Overlap(r, home.hung[i], 0.2f))
			return;
	if (home.numHung < HOME_HUNG)
		home.hung[home.numHung++] = r;
	if (art < 0)
		AddThingAt(piece, (r.x0 + r.x1) * 0.5f, (r.y0 + r.y1) * 0.5f, low, sideFaces[side], 0.9f, 0);
	else {
		FloorRect f = AtWall(room, side, u - w * 0.5f - 0.04f, u + w * 0.5f + 0.04f, 0.0f, 0.02f);
		AddBlockAt(f, low - 0.04f, low + h + 0.04f, T_ROSEWOOD, T_ROSEWOOD, 0);
		AddBlockAt(r, low, low + h, art, art, 0);
	}
}

static void
Pictures(const RoomDef &room, int many)
{
	int from = (int)(HomeRandom() * 4.0f);
	for (int k = 0; k < 8 && many > 0; k++) {
		int side = (from + k) & 3, had = home.numThings + home.numBlocks;
		Picture(room, side, SideLength(room, side) * (k < 4 ? 0.5f : 0.25f), 1.35f, (int)(HomeRandom() * 4.0f));
		if (home.numThings + home.numBlocks > had)
			many--;
	}
}

static void
Plant(const RoomDef &room, int wealth)
{
	int piece = wealth >= 4 && HomeRandom() < 0.5f ? P_PALM_TALL : HomeRandom() < 0.6f ? P_YUCCA : P_PALM_POT;
	PutAtWall(room, piece, piece == P_YUCCA ? 0.85f : piece == P_PALM_POT ? 0.55f : 1.0f, 0.0f, WANT_CORNER, -1, nil, 0);
}

static void
Junk(const RoomDef &room, int many)
{
	static const int bits[] = { P_BOX, P_SACK, P_BOX_BIG, P_TYRE, P_CRATE, P_SACK, P_BOX, P_BIN };
	for (int i = 0; i < many; i++)
		PutAtWall(room, bits[(int)(HomeRandom() * 8.0f)], 0.7f + 0.3f * HomeRandom(), 0.0f, WANT_CORNER, -1, nil, 0);
	// and on the floor
	FloorRect in = Inner(room);
	for (int i = 0; i < many; i++) {
		float x = in.x0 + 0.5f + HomeRandom() * (in.x1 - in.x0 - 1.0f), y = in.y0 + 0.5f + HomeRandom() * (in.y1 - in.y0 - 1.0f);
		FloorRect r = Around(x, y, 0.8f, 0.8f);
		if (FreeGround(room, r, 0.0f)) {
			AddThingAt(HomeRandom() < 0.4f ? P_PIZZA : P_MAGAZINES, x, y, 0.005f, HomeRandom() * 360.0f, 0.7f, 0);
			Take(r, 0.1f);
		}
	}
}

// something flat and square on top of something else
static void
OnTop(int piece, const FloorRect &r, float z, float faces, float size)
{
	AddThingAt(piece, (r.x0 + r.x1) * 0.5f, (r.y0 + r.y1) * 0.5f, z, faces, size, 0);
}

// ------------------------------------------------------------- the rooms

static void
Ceiling(const RoomDef &room, bool great)
{
	const HomeStyle &s = *home.style;
	float w = room.x1 - room.x0, d = room.y1 - room.y0;
	int many = Max(w, d) > 9.0f ? 2 : 1;
	for (int i = 0; i < many; i++) {
		float x = (room.x0 + room.x1) * 0.5f, y = (room.y0 + room.y1) * 0.5f, t = many == 2 ? (i ? 0.25f : -0.25f) : 0.0f;
		if (w > d)
			x += w * t;
		else
			y += d * t;
		float reach = Clamp(Max(w, d) * (many == 2 ? 0.75f : 1.0f) + 2.2f, 4.5f, 9.5f), power = s.wealth == 1 ? 0.75f : 0.95f, low = s.height - 0.55f;
		bool chandelier = s.light == LIGHT_CHANDELIER && great;
		if (chandelier) {
			AddThingAt(P_CHANDELIER, x, y, s.height - pieces[P_CHANDELIER].tall * 0.5f, 0.0f, 0.5f, 0);
			low = s.height - 0.9f;
		} else if (s.light == LIGHT_FAN && great)
			AddThingAt(P_FAN, x, y, s.height - 0.45f, HomeRandom() * 90.0f, 0.75f, 0);
		else if (s.light == LIGHT_BULB) {
			AddBlockAt(Around(x, y, 0.02f, 0.02f), s.height - 0.5f, s.height, T_MARBLE_BLACK, T_MARBLE_BLACK, 0);
			AddBlockAt(Around(x, y, 0.09f, 0.09f), s.height - 0.6f, s.height - 0.5f, T_WHITE, T_WHITE, 0);
		} else
			AddThingAt(P_SHADE, x, y, s.height - 0.56f, 0.0f, 1.0f, 0);
		AddLampAt(x, y, low, power, reach);
	}
}

// In a big room the sofas stand round a table in the middle.
static bool
Island(const RoomDef &room)
{
	const HomeStyle &s = *home.style;
	FloorRect in = Inner(room);
	float w = in.x1 - in.x0, d = in.y1 - in.y0;
	int sofa = s.sofa == P_SOFA_LONG ? P_SOFA_BEIGE : s.sofa, table = s.coffee == P_COFFEE_RED ? P_COFFEE_GLASS : s.coffee;
	float faces = w > d ? 0.0f : 90.0f, fx = w > d ? 1.0f : 0.0f, fy = 1.0f - fx;
	for (int k = 0; k < 15; k++) {
		static const float shift[5] = { 0.0f, 0.8f, -0.8f, 1.6f, -1.6f };
		float x = (in.x0 + in.x1) * 0.5f + shift[k % 5] * fx + shift[k / 5] * fy, y = (in.y0 + in.y1) * 0.5f + shift[k % 5] * fy + shift[k / 5] * fx;
		float o = pieces[table].deep * 0.5f + 0.5f + pieces[sofa].deep * 0.5f;
		int things = home.numThings, taken = home.numTaken, solid = home.numSolid;
		if (PutAt(room, table, x, y, faces, 1.0f, 0.0f, 0) && PutAt(room, sofa, x - fx * o, y - fy * o, faces, 1.0f, 0.0f, 0)
			&& PutAt(room, sofa, x + fx * o, y + fy * o, faces + 180.0f, 1.0f, 0.0f, 0)) {
			float c = pieces[table].across * 0.5f + 0.7f + pieces[s.chair].deep * 0.5f;
			PutAt(room, s.chair, x + fy * c, y + fx * c, w > d ? 270.0f : 180.0f, 1.0f, 0.0f, 0);
			if (s.living == T_GOTHIC)
				AddThingAt(P_TIGER, x, y, 0.004f, faces, 1.0f, 0);
			else if (s.rug >= 0)
				Rug(x, y, w > d ? 5.0f : 3.8f, w > d ? 3.8f : 5.0f, s.rug, 0);
			AddThingAt(P_MAGAZINES, x + 0.2f, y + 0.1f, pieces[table].tall + 0.02f, 30.0f, 0.8f, 0);
			return true;
		}
		home.numThings = things;
		home.numTaken = taken;
		home.numSolid = solid;
	}
	return false;
}

static void
Living(const RoomDef &room, bool shared)
{
	if (!shared && (room.x1 - room.x0) * (room.y1 - room.y0) > 50.0f && Island(room)) {
		const HomeStyle &s = *home.style;
		PutAtWall(room, s.tv, 1.0f, 0.8f, WANT_MIDDLE, -1, nil, 0);
		PutAtWall(room, P_BOOKCASE, 1.0f, 0.6f, WANT_MIDDLE | NO_WINDOW, -1, nil, 0);
		WallSpot c = PutAtWall(room, P_CHEST_WIDE, 1.0f, 0.6f, WANT_MIDDLE, -1, nil, 0);
		if (c.found) {
			OnTop(P_LAMP, c.rect, 0.86f, 0.0f, 0.8f);
			AddLampAt((c.rect.x0 + c.rect.x1) * 0.5f, (c.rect.y0 + c.rect.y1) * 0.5f, 1.6f, 0.5f, 4.0f);
		}
		PutAtWall(room, s.chair, 1.0f, 0.6f, WANT_CORNER, -1, nil, 0);
		PutAtWall(room, P_SOFA_CLUB, 1.0f, 0.6f, WANT_MIDDLE, -1, nil, 0);
		for (int i = 0; i < 4; i++)
			Plant(room, s.wealth);
		Pictures(room, 4);
		return;
	}
	const HomeStyle &s = *home.style;
	const Piece &p = pieces[s.sofa];
	float size = shared && p.across > 2.2f ? 0.88f : 1.0f;
	FloorRect in = Inner(room);
	float w = in.x1 - in.x0, d = in.y1 - in.y0;
	int sofa = s.sofa;
	if (sofa == P_SOFA_LONG && Max(w, d) < 7.5f)
		sofa = P_SOFA_BEIGE;
	WallSpot spot = PutAtWall(room, sofa, size, shared ? 1.0f : 1.7f, WANT_MIDDLE | WANT_CLEAR, -1, nil, 0);
	if (!spot.found)
		spot = PutAtWall(room, sofa = P_SOFA_BLACK, 0.9f, 0.9f, WANT_MIDDLE, -1, nil, 0);
	if (!spot.found)
		return;
	float a = DEGTORAD(sideFaces[spot.side]), fx = Cos(a), fy = Sin(a);
	float sx = (spot.rect.x0 + spot.rect.x1) * 0.5f, sy = (spot.rect.y0 + spot.rect.y1) * 0.5f;
	float deep = pieces[sofa].deep * size;
	if (s.wealth >= 2)
		Picture(room, spot.side, spot.u, 1.3f, home.random >> 20);
	// what it looks at, before the table gets in the way
	int opposite = spot.side ^ 1;
	CVector across_(sx + fx * 9.0f, sy + fy * 9.0f, 0.0f);
	WallSpot tv = PutAtWall(room, s.tv, s.tv == P_TV_BOARD && shared ? 0.85f : 1.0f, 0.5f, 0, opposite, &across_, 0);
	if (!tv.found)
		tv = PutAtWall(room, P_TV_STAND, 0.9f, 0.4f, WANT_CORNER, -1, &across_, 0);
	// the table in front, a rug under it, a chair at its side
	const Piece &c = pieces[s.coffee];
	float tableSize = s.coffee == P_COFFEE_ROUND && Min(w, d) < 5.0f ? 0.7f : 0.95f, half = c.deep * tableSize * 0.5f;
	float away = deep * 0.5f + 0.42f + half, cx = sx + fx * away, cy = sy + fy * away;
	bool table = PutAt(room, s.coffee, cx, cy, sideFaces[spot.side], tableSize, 0.0f, 0);
	if (!table && s.coffee != P_COFFEE_RED) {
		away = deep * 0.5f + 0.85f;
		cx = sx + fx * away;
		cy = sy + fy * away;
		table = PutAt(room, P_COFFEE_RED, cx, cy, sideFaces[spot.side], 0.8f, 0.0f, 0);
	}
	if (table && s.rug >= 0) {
		float along = Min(pieces[sofa].across + 0.4f, 3.2f), out = 2.0f;
		if (s.living == T_GOTHIC)
			AddThingAt(P_TIGER, cx, cy, 0.004f, sideFaces[spot.side], 0.7f, 0);
		else
			Rug(cx, cy, Abs(fx) < 0.5f ? along : out, Abs(fx) < 0.5f ? out : along, s.rug, 0);
	}
	if (table && s.coffee != P_CRATE && HomeRandom() < 0.6f)
		AddThingAt(P_MAGAZINES, cx + fy * 0.25f, cy + fx * 0.25f, c.tall * tableSize + 0.02f, HomeRandom() * 360.0f, 0.8f, 0);
	int chairs = shared ? 1 : Min(w, d) > 6.0f ? 2 : 1;
	for (int k = 0, put = 0; k < 4 && put < chairs; k++) {
		float side = (k & 1) != ((home.random >> 18) & 1) ? 1.0f : -1.0f, off = c.across * tableSize * 0.5f + pieces[s.chair].deep * 0.5f + (k < 2 ? 0.45f : 0.75f);
		float x = cx - fy * side * off, y = cy + fx * side * off;
		// looking at the table
		if (PutAt(room, s.chair, x, y, sideFaces[spot.side] - 90.0f * side, 1.0f, 0.02f, 0))
			put++;
	}
	if (s.wealth >= 4) {
		CVector at(sx, sy, 0.0f);
		WallSpot t = PutAtWall(room, P_SIDE_TABLE, 0.85f, 0.0f, 0, spot.side, &at, 0);
		if (t.found) {
			OnTop(P_LAMP, t.rect, 0.5f, 0.0f, 0.8f);
			AddLampAt((t.rect.x0 + t.rect.x1) * 0.5f, (t.rect.y0 + t.rect.y1) * 0.5f, 1.2f, 0.4f, 3.0f);
		}
	}
	if (s.wealth >= 5 && w * d > 45.0f)
		PutAtWall(room, P_BOOKCASE, 1.0f, 0.6f, WANT_MIDDLE | NO_WINDOW, -1, nil, 0);
	if (w * d > 60.0f) {
		// room for a second corner to sit in
		WallSpot two = PutAtWall(room, s.sofa == P_SOFA_LONG ? P_SOFA_CLUB : s.sofa, 1.0f, 1.4f, WANT_MIDDLE, -1, nil, 0);
		if (two.found) {
			float b = DEGTORAD(sideFaces[two.side]), o = pieces[P_SOFA_CLUB].deep * 0.5f + 1.1f;
			PutAt(room, P_COFFEE_RED, (two.rect.x0 + two.rect.x1) * 0.5f + Cos(b) * o, (two.rect.y0 + two.rect.y1) * 0.5f + Sin(b) * o, sideFaces[two.side], 0.8f, 0.0f, 0);
			Picture(room, two.side, two.u, 1.35f, home.random >> 21);
		}
	}
	if (s.wealth >= 2)
		Plant(room, s.wealth);
	if (s.wealth >= 4)
		Plant(room, s.wealth);
	if (s.wealth >= 3)
		Pictures(room, w * d > 45.0f ? 3 : 1);
	if (s.wealth == 1)
		Junk(room, 3);
}

static void
Bedroom(const RoomDef &room, bool shared, bool first)
{
	const HomeStyle &s = *home.style;
	int bed = first || s.wealth < 4 ? s.bedPiece : P_BED_PINE;
	FloorRect in = Inner(room);
	float size = bed == P_BED_PINE ? 0.92f : bed == P_BED_MODERN ? 0.9f : 1.0f;
	if (Min(in.x1 - in.x0, in.y1 - in.y0) < 3.5f && bed != P_BED_PINE)
		size *= 0.85f;
	// something else than the big teak bed where the poor sleep
	uint32 cover = s.wealth == 1 ? 0xC0B090 : s.wealth == 2 && bed == P_BED_PINE ? 0xE8D8C0 : 0;
	WallSpot spot = PutAtWall(room, bed, size, 0.45f, (bed == P_BED_PINE && s.wealth < 3 ? WANT_CORNER : WANT_MIDDLE) | WANT_CLEAR, -1, nil, cover);
	if (!spot.found)
		spot = PutAtWall(room, bed = P_BED_PINE, size = 0.8f, 0.3f, WANT_CORNER, -1, nil, cover);
	if (spot.found) {
		CVector at((spot.rect.x0 + spot.rect.x1) * 0.5f, (spot.rect.y0 + spot.rect.y1) * 0.5f, 0.0f);
		if (bed == P_BED_MODERN)
			AddLampAt(at.x, at.y, 1.5f, 0.45f, 4.0f);
		else if (s.wealth >= 2)
			for (int k = 0; k < (s.wealth >= 3 ? 2 : 1); k++) {
				WallSpot n = PutAtWall(room, P_NIGHT_TABLE, 0.95f, 0.0f, 0, spot.side, &at, 0);
				if (n.found)
					AddLampAt((n.rect.x0 + n.rect.x1) * 0.5f, (n.rect.y0 + n.rect.y1) * 0.5f, 1.1f, 0.5f, 3.8f);
			}
		if (s.wealth >= 2)
			Picture(room, spot.side, spot.u, bed == P_BED_TEAK ? 1.6f : 1.35f, home.random >> 19);
		if (s.wealth >= 4 && s.rug >= 0) {
			float a = DEGTORAD(sideFaces[spot.side]), o = pieces[bed].deep * size * 0.5f + 0.6f;
			float x = at.x + Cos(a) * o, y = at.y + Sin(a) * o;
			FloorRect r = Around(x, y, Abs(Cos(a)) < 0.5f ? 2.2f : 1.3f, Abs(Cos(a)) < 0.5f ? 1.3f : 2.2f);
			if (r.x0 > in.x0 && r.y0 > in.y0 && r.x1 < in.x1 && r.y1 < in.y1)
				AddBlockAt(r, 0.0f, 0.011f, s.rug, s.rug, 0);
		}
	}
	if (shared)
		return;
	if (s.wealth == 1) {
		PutAtWall(room, P_CRATE, 0.9f, 0.3f, WANT_CORNER, -1, nil, 0);
		Junk(room, 2);
		return;
	}
	// clothes: the painted wardrobe, or one of the style's own wood
	float wide = s.wealth >= 4 ? 2.4f : 1.5f, tall = 2.2f;
	if (s.wealth <= 2 || s.wealth == 3 && s.cupboard == T_CUPBOARD)
		PutAtWall(room, P_WARDROBE, 0.93f, 0.7f, WANT_CORNER | NO_WINDOW, -1, nil, s.wealth == 2 ? 0xE0E0C8 : 0);
	else {
		WallSpot w = FindWall(room, wide, 0.62f, tall, 0.7f, WANT_CORNER | NO_WINDOW, -1, nil);
		if (w.found) {
			AddBlockAt(w.rect, 0.0f, tall, s.cupboard, s.top, 0);
			FloorRect k = AtWall(room, w.side, w.u - wide * 0.5f - 0.03f, w.u + wide * 0.5f + 0.03f, 0.0f, 0.67f);
			AddBlockAt(k, tall, tall + 0.05f, s.top, s.top, 0);
			// a dark gap between the doors
			for (int i = 1; i < (wide > 2.0f ? 4 : 2); i++) {
				float u = w.u - wide * 0.5f + i * wide / (wide > 2.0f ? 4 : 2);
				AddBlockAt(AtWall(room, w.side, u - 0.006f, u + 0.006f, 0.63f, 0.646f), 0.04f, tall - 0.04f, T_MARBLE_BLACK, T_MARBLE_BLACK, 0);
			}
			Take(w.rect, tall);
			Solid(w.rect, 0.0f, tall);
		}
	}
	int chest = s.wealth >= 5 ? P_CHEST_WIDE : s.wealth == 4 ? P_CHEST : P_DRAWERS;
	PutAtWall(room, chest, 1.0f, 0.6f, WANT_MIDDLE, -1, nil, chest == P_DRAWERS && s.wealth == 2 ? 0xE0E0C8 : 0);
	if (s.wealth >= 4) {
		PutAtWall(room, s.chair, 1.0f, 0.4f, WANT_CORNER, -1, nil, 0);
		Plant(room, s.wealth);
	}
	if (s.wealth >= 3)
		Pictures(room, 1);
}

// Cupboards along the longest free stretch of wall, with cooker, sink and fridge.
static void
Kitchen(const RoomDef &room, bool shared)
{
	const HomeStyle &s = *home.style;
	float most = s.wealth == 1 ? 2.6f : s.wealth == 2 ? 3.3f : 5.0f, across = 0.0f;
	WallSpot spot;
	spot.found = false;
	for (across = most; across > 1.75f && !spot.found; across -= 0.2f)
		spot = FindWall(room, across, 0.64f, 0.9f, 0.75f, (shared ? WANT_CORNER : WANT_MIDDLE) | WANT_CLEAR, -1, nil);
	if (!spot.found)
		return;
	across += 0.2f;
	int side = spot.side;
	float u0 = spot.u - across * 0.5f, u1 = u0 + across;
	float cool = 0.96f, fridge = 1.45f;
	// the fridge where there is no window
	bool swap = GapInWall(room, side, u0, u0 + cool, true);
	float f0 = swap ? u1 - cool : u0, start = swap ? u0 : u0 + cool, end = swap ? u1 - cool : u1;
	FloorRect r = AtWall(room, side, f0, f0 + cool, 0.0f, 0.62f);
	AddThingAt(P_FRIDGE, (r.x0 + r.x1) * 0.5f, (r.y0 + r.y1) * 0.5f, 0.0f, sideFaces[side], fridge, s.wealth == 1 ? 0xC8C0A8 : 0);
	Solid(r, 0.0f, 1.5f);
	Take(r, 1.5f);
	// the cooker has a hood, so not at the window either
	float left = end - start, c0 = start + Clamp(left * 0.35f, 0.0f, 1.2f);
	if (left < 1.5f)
		c0 = start;
	for (int k = 0; k < 8 && GapInWall(room, side, c0, c0 + 0.68f, true); k++)
		c0 = start + (left - 0.7f) * k / 7.0f;
	r = AtWall(room, side, c0, c0 + 0.7f, 0.0f, 0.70f);
	AddThingAt(P_COOKER, (r.x0 + r.x1) * 0.5f, (r.y0 + r.y1) * 0.5f, 0.0f, sideFaces[side], 1.0f, 0);
	for (int part = 0; part < 2; part++) {
		float a = part ? c0 + 0.7f : start, b = part ? end : c0;
		if (b - a < 0.15f)
			continue;
		AddBlockAt(AtWall(room, side, a, b, 0.0f, 0.56f), 0.08f, 0.86f, s.cupboard, s.top, 0);
		AddBlockAt(AtWall(room, side, a, b, 0.0f, 0.50f), 0.0f, 0.08f, T_MARBLE_BLACK, T_MARBLE_BLACK, 0);
		AddBlockAt(AtWall(room, side, a, b, 0.0f, 0.62f), 0.86f, 0.90f, s.top, s.top, 0);
		if (s.wealth >= 2)      // tiles behind
			AddBlockAt(AtWall(room, side, a, b, 0.0f, 0.012f), 0.90f, 1.12f, s.bath, s.bath, 0);
		bool sink = b - a > 0.85f && (part || c0 - start > end - c0 - 0.7f);
		if (sink) {
			float m = (a + b) * 0.5f, w = Min(0.36f, (b - a) * 0.4f);
			AddBlockAt(AtWall(room, side, m - w, m + w, 0.09f, 0.53f), 0.90f, 0.912f, T_CHROME, T_CHROME, 0);
			AddBlockAt(AtWall(room, side, m - 0.2f, m + 0.2f, 0.16f, 0.46f), 0.912f, 0.914f, T_MARBLE_BLACK, T_MARBLE_BLACK, 0x909090);
			AddBlockAt(AtWall(room, side, m - 0.02f, m + 0.02f, 0.05f, 0.09f), 0.90f, 1.13f, T_CHROME, T_CHROME, 0);
			AddBlockAt(AtWall(room, side, m - 0.02f, m + 0.02f, 0.05f, 0.26f), 1.11f, 1.14f, T_CHROME, T_CHROME, 0);
		}
		if (s.wealth >= 2 && !GapInWall(room, side, a - 0.05f, b + 0.05f, true)) {
			AddBlockAt(AtWall(room, side, a, b, 0.0f, 0.32f), 1.45f, 2.10f, s.cupboard, s.top, 0);
			Solid(AtWall(room, side, a, b, 0.0f, 0.32f), 1.45f, 2.10f);
		}
	}
	r = AtWall(room, side, start, end, 0.0f, 0.64f);
	Solid(r, 0.0f, 0.90f);
	Take(r, 0.95f);
	if (shared)
		return;
	// a table where one fits
	FloorRect in = Inner(room);
	for (int k = 0; k < 12; k++) {
		float size = k < 6 ? 1.0f : 0.85f, need = pieces[s.table].across * size;
		if (in.x1 - in.x0 < need || in.y1 - in.y0 < need)
			continue;
		float x = in.x0 + need * 0.5f + HomeRandom() * (in.x1 - in.x0 - need), y = in.y0 + need * 0.5f + HomeRandom() * (in.y1 - in.y0 - need);
		if (PutAt(room, s.table == P_TABLE_BAR ? P_TABLE_WOOD : s.table, x, y, 90.0f, size, 0.02f, 0))
			break;
	}
	PutAtWall(room, P_BIN, 0.7f, 0.0f, WANT_CORNER, -1, nil, 0);
	if (s.wealth == 1)
		Junk(room, 1);
}

static void
Bathroom(const RoomDef &room)
{
	const HomeStyle &s = *home.style;
	uint32 china = s.wealth == 1 ? 0xC8C0A0 : s.wealth == 2 ? 0xE8E4D4 : 0;
	// the bath, or only a shower tray
	float w = s.wealth >= 5 ? 2.2f : 1.75f, d = s.wealth >= 5 ? 1.1f : 0.78f;
	WallSpot b = FindWall(room, w, d, 0.6f, 0.3f, WANT_CORNER | WANT_CLEAR, -1, nil);
	if (b.found && s.wealth > 1) {
		float a = b.u - w * 0.5f, e = b.u + w * 0.5f, t = 0.09f;
		int rim = s.wealth >= 5 ? s.floorBath : T_WHITE;
		if (s.wealth >= 5)
			t = 0.2f;
		AddBlockAt(AtWall(room, b.side, a, e, 0.0f, t), 0.0f, 0.56f, rim, rim, china);
		AddBlockAt(AtWall(room, b.side, a, e, d - t, d), 0.0f, 0.56f, rim, rim, china);
		AddBlockAt(AtWall(room, b.side, a, a + t, t, d - t), 0.0f, 0.56f, rim, rim, china);
		AddBlockAt(AtWall(room, b.side, e - t, e, t, d - t), 0.0f, 0.56f, rim, rim, china);
		AddBlockAt(AtWall(room, b.side, a + t, e - t, t, d - t), 0.0f, 0.14f, T_WHITE, T_WHITE, china);
		AddBlockAt(AtWall(room, b.side, a + 0.02f, a + 0.16f, d * 0.5f - 0.03f, d * 0.5f + 0.03f), 0.72f, 0.77f, T_CHROME, T_CHROME, 0);
		Take(b.rect, 0.6f);
		Solid(b.rect, 0.0f, 0.56f);
	} else {
		b = FindWall(room, 0.95f, 0.95f, 0.2f, 0.2f, WANT_CORNER, -1, nil);
		if (b.found) {
			AddBlockAt(b.rect, 0.0f, 0.12f, T_WHITE, T_CONCRETE, china);
			AddBlockAt(AtWall(room, b.side, b.u - 0.02f, b.u + 0.02f, 0.0f, 0.04f), 0.8f, 2.05f, T_CHROME, T_CHROME, 0);
			AddBlockAt(AtWall(room, b.side, b.u - 0.08f, b.u + 0.08f, 0.02f, 0.26f), 2.02f, 2.06f, T_CHROME, T_CHROME, 0);
			Take(b.rect, 0.2f);
			Solid(b.rect, 0.0f, 0.12f);
		}
	}
	WallSpot t = FindWall(room, 0.6f, 0.68f, 0.9f, 0.4f, 0, -1, nil);
	if (t.found) {
		AddBlockAt(AtWall(room, t.side, t.u - 0.20f, t.u + 0.20f, 0.0f, 0.20f), 0.38f, 0.80f, T_WHITE, T_WHITE, china);
		AddBlockAt(AtWall(room, t.side, t.u - 0.13f, t.u + 0.13f, 0.20f, 0.57f), 0.0f, 0.36f, T_WHITE, T_WHITE, china);
		AddBlockAt(AtWall(room, t.side, t.u - 0.19f, t.u + 0.19f, 0.20f, 0.64f), 0.36f, 0.42f, s.wealth >= 4 ? s.cupboard : T_WHITE, s.wealth >= 4 ? s.cupboard : T_WHITE, china);
		Take(t.rect, 0.9f);
		Solid(t.rect, 0.0f, 0.8f);
	}
	float wide = s.wealth >= 4 ? 1.6f : s.wealth >= 2 ? 0.9f : 0.55f;
	WallSpot k = FindWall(room, wide, 0.5f, 0.9f, 0.5f, WANT_MIDDLE | NO_WINDOW, -1, nil);
	if (!k.found)
		k = FindWall(room, wide = 0.55f, 0.5f, 0.9f, 0.3f, NO_WINDOW, -1, nil);
	if (k.found) {
		float a = k.u - wide * 0.5f, e = k.u + wide * 0.5f;
		if (s.wealth >= 2)
			AddBlockAt(AtWall(room, k.side, a + 0.03f, e - 0.03f, 0.0f, 0.44f), 0.0f, 0.80f, s.cupboard, s.top, 0);
		else
			AddBlockAt(AtWall(room, k.side, k.u - 0.08f, k.u + 0.08f, 0.0f, 0.2f), 0.0f, 0.74f, T_WHITE, T_WHITE, china);
		AddBlockAt(AtWall(room, k.side, a, e, 0.0f, 0.48f), s.wealth >= 2 ? 0.80f : 0.72f, 0.86f, T_WHITE, s.wealth >= 4 ? s.top : T_WHITE, china);
		AddBlockAt(AtWall(room, k.side, k.u - 0.2f, k.u + 0.2f, 0.10f, 0.40f), 0.86f, 0.866f, T_CHROME, T_CHROME, 0);
		AddBlockAt(AtWall(room, k.side, k.u - 0.02f, k.u + 0.02f, 0.03f, 0.18f), 0.86f, 1.0f, T_CHROME, T_CHROME, 0);
		AddBlockAt(AtWall(room, k.side, k.u - wide * 0.4f, k.u + wide * 0.4f, 0.0f, 0.02f), 1.15f, 1.85f, T_CHROME, T_CHROME, s.wealth == 1 ? 0x909890 : 0);
		if (s.wealth >= 3) {
			FloorRect r = AtWall(room, k.side, k.u - 0.24f, k.u + 0.24f, 0.0f, 0.24f);
			AddThingAt(P_WALL_LAMP, (r.x0 + r.x1) * 0.5f, (r.y0 + r.y1) * 0.5f, 1.95f, sideFaces[k.side], 0.8f, 0);
		}
		if (wide > 1.4f) {
			FloorRect r = AtWall(room, k.side, e - 0.45f, e - 0.05f, 0.05f, 0.45f);
			AddThingAt(P_TOWELS, (r.x0 + r.x1) * 0.5f, (r.y0 + r.y1) * 0.5f, 0.865f, sideFaces[k.side], 0.75f, 0);
		}
		Take(k.rect, 1.9f);
		Solid(k.rect, 0.0f, 0.86f);
	}
	if (s.wealth >= 4)
		Plant(room, 3);
}

static void
Dining(const RoomDef &room)
{
	const HomeStyle &s = *home.style;
	float x = (room.x0 + room.x1) * 0.5f, y = (room.y0 + room.y1) * 0.5f;
	if (s.rug >= 0)
		Rug(x, y, 3.0f, 3.0f, s.rug == T_RUG_PERSIAN ? T_RUG_PERSIAN : -1, 0);
	for (int k = 0; k < 9; k++) {
		float dx = ((k % 3) - 1) * 0.6f, dy = ((k / 3) - 1) * 0.6f;
		if (PutAt(room, s.table, x + (k ? dx : 0.0f), y + (k ? dy : 0.0f), 90.0f, k ? 0.95f : 1.05f, 0.0f, 0))
			break;
	}
	WallSpot c = PutAtWall(room, s.wealth >= 5 ? P_CHEST_WIDE : P_CHEST, 1.0f, 0.5f, WANT_MIDDLE, -1, nil, 0);
	if (c.found)
		Picture(room, c.side, c.u, 1.6f, home.random >> 20);
	Plant(room, s.wealth);
	Pictures(room, 2);
}

static void
Study(const RoomDef &room)
{
	const HomeStyle &s = *home.style;
	if (s.wealth >= 5 || s.study == T_LIBRARY) {
		PutAtWall(room, P_BOOKCASE, 1.0f, 0.7f, WANT_MIDDLE | NO_WINDOW, -1, nil, 0);
		if (Max(room.x1 - room.x0, room.y1 - room.y0) > 5.8f)
			PutAtWall(room, P_BOOKCASE, 1.0f, 0.7f, WANT_MIDDLE | NO_WINDOW, -1, nil, 0);
	}
	float x = (room.x0 + room.x1) * 0.5f, y = (room.y0 + room.y1) * 0.5f;
	for (int k = 0; k < 9; k++) {
		float dx = ((k % 3) - 1) * 0.5f, dy = ((k / 3) - 1) * 0.5f, size = Min(room.x1 - room.x0, room.y1 - room.y0) < 5.0f ? 0.75f : 1.0f;
		if (PutAt(room, P_DESK, x + (k ? dx : 0.0f), y + (k ? dy : 0.0f), 270.0f, size, 0.1f, 0)) {
			float dyy = y + (k ? dy : 0.0f), dxx = x + (k ? dx : 0.0f);
			PutAt(room, P_CHAIR_OFFICE, dxx, dyy + 1.05f * size + 0.1f, 270.0f, 1.0f, -0.1f, 0);
			AddThingAt(P_LAMP, dxx - 0.9f * size, dyy, 0.72f * size, 0.0f, 0.7f, 0);
			AddLampAt(dxx - 0.9f * size, dyy, 1.4f, 0.4f, 3.0f);
			break;
		}
	}
	if (s.wealth >= 5)
		PutAtWall(room, P_SAFE, 0.8f, 0.4f, WANT_CORNER, -1, nil, 0);
	PutAtWall(room, s.chair, 1.0f, 0.4f, WANT_CORNER, -1, nil, 0);
	Plant(room, s.wealth);
	Pictures(room, 2);
}

static void
Hall(const RoomDef &room)
{
	const HomeStyle &s = *home.style;
	bool great = Min(room.x1 - room.x0, room.y1 - room.y0) > 5.0f;
	if (s.wealth >= 5 || s.wealth == 3 && HomeRandom() < 0.6f) {
		// a grandfather clock, made for a corner: its back is to -x +y
		FloorRect in = Inner(room);
		FloorRect r = { in.x0 + 0.01f, in.y1 - 0.56f, in.x0 + 0.56f, in.y1 - 0.01f };
		if (FreeGround(room, r, 0.0f) && Walkable(&r)) {
			AddThingAt(P_CLOCK, (r.x0 + r.x1) * 0.5f, (r.y0 + r.y1) * 0.5f, 0.0f, 315.0f, 1.0f, 0);
			Take(r, 2.06f);
			Solid(r, 0.0f, 2.06f);
		}
	}
	if (s.wealth >= 2) {
		WallSpot c = PutAtWall(room, s.wealth >= 5 && great ? P_CHEST_WIDE : P_CABINET, 1.0f, 0.4f, WANT_MIDDLE, -1, nil, 0);
		if (c.found && s.wealth >= 3)
			Picture(room, c.side, c.u, 1.5f, home.random >> 20);
	}
	if (great) {
		float x = (room.x0 + room.x1) * 0.5f, y = (room.y0 + room.y1) * 0.5f;
		Rug(x, y, 3.0f, 4.2f, s.rug, 0);
		PutAtWall(room, P_SOFA_CLUB, 1.0f, 0.6f, WANT_MIDDLE, -1, nil, 0);
		PutAtWall(room, P_PALM_TALL, 1.1f, 0.0f, WANT_CORNER, -1, nil, 0);
		PutAtWall(room, P_PALM_TALL, 1.1f, 0.0f, WANT_CORNER, -1, nil, 0);
	} else if (s.wealth >= 3)
		Plant(room, s.wealth);
	if (s.wealth >= 2)
		Pictures(room, great ? 4 : s.wealth >= 3 ? 2 : 1);
	if (s.wealth == 1)
		Junk(room, 1);
}

#include "SmartWork.inl"

static bool
WideFront(int front)
{
	switch (front) {
	case T_FRONT_BARS: case T_FRONT_GLASS: case T_FRONT_HOTEL: case T_FRONT_PLANKS: case T_FRONT_PATIO: case T_FRONT_GRILLE:
	case T_FRONT_CURVES: case T_FRONT_MARBLE: case T_FRONT_NOTICE: case T_FRONT_LATTICE: case T_FRONT_LOBBY: case T_FRONT_LOBBY_GREEN:
	case T_FRONT_HANDLES: case T_FRONT_WINDOWS: case T_FRONT_VENTS: case T_FRONT_SERVICE: case T_FRONT_YARD: case T_FRONT_RED:
	case T_FRONT_SLIDING: case T_FRONT_BRONZE: case T_FRONT_FOLDING: case T_FRONT_ORANGE:
		return true;
	}
	return false;
}

// The whole home, ready to be built. The same numbers always give the same home.
static const RoomPlan*
PlanHome(const Home &h)
{
	const HomeStyle &s = homeStyles[h.style];
	const FloorPlan &f = floorPlans[h.plan];
	home.style = &s;
	home.numRooms = home.numGaps = home.numLamps = home.numThings = home.numBlocks = home.numSolid = home.numTaken = home.numHung = 0;
	home.random = h.seed * 7919 + h.plan * 104729 + h.style;
	for (int i = 0; i < 4; i++)
		HomeRandom();
	float m = h.mirror ? -h.size : h.size;
	for (int i = 0; i < PLAN_ROOMS; i++) {
		const PlanRoom &p = f.rooms[i];
		if (p.x0 == p.x1)
			break;
		RoomDef &r = home.rooms[home.numRooms];
		home.kinds[home.numRooms++] = p.kind;
		r.x0 = Min(p.x0 * m, p.x1 * m);
		r.x1 = Max(p.x0 * m, p.x1 * m);
		r.y0 = p.y0 * h.size;
		r.y1 = p.y1 * h.size;
		r.skirt = s.skirt;
		r.ceiling = s.ceiling;
		r.wallTint = h.living;
		r.floorTint = 0;
		switch (p.kind) {
		case K_HALL: r.wall = s.hall; r.floor = s.wealth >= 4 ? s.floorKitchen : s.floorLiving; break;
		case K_KITCHEN: r.wall = s.kitchen; r.floor = s.floorKitchen; r.wallTint = 0; break;
		case K_BED: r.wall = s.bed; r.floor = s.floorBed; r.wallTint = h.bed; break;
		case K_BATH: r.wall = s.bath; r.floor = s.floorBath; r.wallTint = 0; r.skirt = -1; break;
		case K_STUDY: r.wall = s.study; r.floor = s.floorBed; r.wallTint = 0; break;
		case K_STORE: r.wall = s.living; r.floor = s.floorKitchen; break;
		case K_RECEPTION: r.wall = s.hall; r.floor = s.floorKitchen; r.wallTint = 0; break;
		case K_PRIVATE: r.wall = s.bed; r.floor = s.floorBed; r.wallTint = h.bed; break;
		case K_BOSS: case K_MEETING: r.wall = s.study; r.floor = s.floorBed; r.wallTint = 0; break;
		case K_ARCHIVE: case K_STOCK: r.wall = s.hall; r.floor = s.floorKitchen; r.wallTint = 0; break;
		case K_STAFF: r.wall = s.kitchen; r.floor = s.floorKitchen; r.wallTint = 0; break;
		case K_TOILETS: case K_GALLEY: r.wall = s.bath; r.floor = s.floorBath; r.wallTint = 0; r.skirt = -1; break;
		default: r.wall = s.living; r.floor = s.floorLiving; break;
		}
		if (homeTex[r.wall].up == 0.0f && s.trade == TRADE_NONE)
			r.skirt = -1;       // painted on already
	}
	for (int i = 0; i < PLAN_GAPS && f.gaps[i].width > 0.0f; i++) {
		const PlanGap &p = f.gaps[i];
		GapDef &g = home.gaps[home.numGaps++];
		g.kind = p.kind;
		g.x = p.x * m;
		g.y = p.y * h.size;
		g.alongX = p.alongX;
		g.width = p.kind == GAP_WINDOW || p.kind == GAP_OPEN ? p.width * h.size : p.width;
		if (p.kind == GAP_FRONT && WideFront(h.front))
			g.width = Max(g.width, 1.5f); // two wings, or a pane beside it
		g.low = p.kind == GAP_WINDOW ? s.windowLow : 0.0f;
		g.high = p.kind == GAP_WINDOW ? Min(s.height - 0.3f, 2.25f + (s.height - 2.8f) * 0.6f) : p.kind == GAP_OPEN ? Min(s.height - 0.35f, 3.3f) : 2.15f;
		if (p.kind == GAP_FRONT && s.trade)
			g.high = p.width > 2.5f ? 3.0f : 2.4f;
		// over a sink or a bath it starts higher
		if (p.kind == GAP_WINDOW)
			for (int k = 0; k < home.numRooms; k++)
				if ((home.kinds[k] == K_KITCHEN || home.kinds[k] == K_BATH) && g.x > home.rooms[k].x0 - 0.1f && g.x < home.rooms[k].x1 + 0.1f
					&& g.y > home.rooms[k].y0 - 0.1f && g.y < home.rooms[k].y1 + 0.1f)
					g.low = 1.2f;
				else if (s.trade && OnEdge(home.rooms[k], g))
					WorkWindow(home.kinds[k], g);
		if (Passage(g))
			Take(DoorGround(g, g.kind == GAP_FRONT ? 1.5f : g.kind == GAP_OPEN ? 0.5f : 0.95f, g.kind == GAP_OPEN ? -0.25f : 0.05f), 0.0f);
	}
	home.in = CVector(f.inX * m, f.inY * h.size, 0.0f);
	Take(Around(home.in.x, home.in.y, 1.0f, 1.2f), 0.0f);

	bool bed = true;
	// what cannot go anywhere else first
	for (int i = 0; i < home.numRooms; i++)
		if (home.kinds[i] == K_LIVING_KITCHEN)
			Kitchen(home.rooms[i], true);
	for (int i = 0; i < home.numRooms; i++) {
		const RoomDef &room = home.rooms[i];
		switch (home.kinds[i]) {
		case K_HALL: Hall(room); break;
		case K_LIVING: Living(room, false); break;
		case K_LIVING_KITCHEN: Living(room, true); break;
		case K_KITCHEN: Kitchen(room, false); break;
		case K_BED: Bedroom(room, false, bed); bed = false; break;
		case K_STUDIO: Bedroom(room, true, true); Living(room, true); break;
		case K_BATH: Bathroom(room); break;
		case K_DINING: Dining(room); break;
		case K_STUDY: Study(room); break;
		case K_STORE: Junk(room, 7); break;
		default: WorkRoom(room, home.kinds[i]); break;
		}
		if (s.trade == TRADE_NONE)
			Ceiling(room, home.kinds[i] != K_KITCHEN && home.kinds[i] != K_BATH && Min(room.x1 - room.x0, room.y1 - room.y0) > 3.2f);
	}
	// curtains, not over a kitchen sink
	if (s.wealth >= 2 && s.trade == TRADE_NONE)
		for (int i = 0; i < home.numGaps; i++) {
			const GapDef &g = home.gaps[i];
			if (g.kind != GAP_WINDOW || g.low > 1.1f)
				continue;
			for (int k = 0; k < home.numRooms; k++) {
				const RoomDef &r = home.rooms[k];
				float in = WALL_HALF + 0.07f, size = (g.high - g.low + 0.35f) / pieces[P_CURTAIN].tall;
				float x = g.alongX ? g.x : g.x < (r.x0 + r.x1) * 0.5f ? r.x0 + in : r.x1 - in, y = !g.alongX ? g.y : g.y < (r.y0 + r.y1) * 0.5f ? r.y0 + in : r.y1 - in;
				if (Abs(g.alongX ? y - g.y : x - g.x) > 0.3f || (g.alongX ? g.x < r.x0 || g.x > r.x1 : g.y < r.y0 || g.y > r.y1))
					continue;
				float faces = g.alongX ? (y > g.y ? 90.0f : 270.0f) : x > g.x ? 0.0f : 180.0f, o = g.width * 0.5f + 0.02f;
				for (int side = -1; side <= 1; side += 2)
					AddThingAt(P_CURTAIN, x + (g.alongX ? o * side : 0.0f), y + (g.alongX ? 0.0f : o * side), g.low - 0.2f, faces, size, 0);
				break;
			}
		}

	// which of them can you see through?
	for (int i = 0, n = 0; i < home.numGaps; i++)
		if (home.gaps[i].kind == GAP_WINDOW && (h.views >> n++ & 1))
			home.gaps[i].kind = GAP_VIEW;

	RoomPlan &p = home.plan;
	p.height = s.height;
	p.tex = homeTex;
	p.numTex = NUM_HOME_TEX;
	p.frame = s.trim;
	p.pane = s.pane;
	p.front = h.front;
	p.glass = T_WHITE;
	p.outer = s.wealth == 1 ? s.living : T_PLASTER_ROUGH;
	p.rooms = home.rooms;
	p.numRooms = home.numRooms;
	p.gaps = home.gaps;
	p.numGaps = home.numGaps;
	p.lamps = home.lamps;
	p.numLamps = home.numLamps;
	p.things = home.things;
	p.numThings = home.numThings;
	p.blocks = home.blocks;
	p.numBlocks = home.numBlocks;
	p.solid = home.solid;
	p.numSolid = home.numSolid;
	p.in = home.in;
	return &p;
}
