/*!40101 SET @OLD_CHARACTER_SET_CLIENT=@@CHARACTER_SET_CLIENT */;
/*!40101 SET @OLD_CHARACTER_SET_RESULTS=@@CHARACTER_SET_RESULTS */;
/*!40101 SET @OLD_COLLATION_CONNECTION=@@COLLATION_CONNECTION */;
/*!40101 SET NAMES utf8 */;
/*!40103 SET @OLD_TIME_ZONE=@@TIME_ZONE */;
/*!40103 SET TIME_ZONE='+00:00' */;
/*!40014 SET @OLD_UNIQUE_CHECKS=@@UNIQUE_CHECKS, UNIQUE_CHECKS=0 */;
/*!40014 SET @OLD_FOREIGN_KEY_CHECKS=@@FOREIGN_KEY_CHECKS, FOREIGN_KEY_CHECKS=0 */;
/*!40101 SET @OLD_SQL_MODE=@@SQL_MODE, SQL_MODE='NO_AUTO_VALUE_ON_ZERO' */;
/*!40111 SET @OLD_SQL_NOTES=@@SQL_NOTES, SQL_NOTES=0 */;

--
-- Table structure for table `item_weapon`
--

DROP TABLE IF EXISTS `item_weapon`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `item_weapon` (
  `itemId` smallint(5) unsigned NOT NULL DEFAULT '0',
  `name` text,
  `skill` tinyint(2) unsigned NOT NULL DEFAULT '0',
  `subskill` tinyint(2) NOT NULL DEFAULT '0',
  `ilvl_skill` smallint(3) NOT NULL DEFAULT '0',
  `ilvl_parry` smallint(3) NOT NULL DEFAULT '0',
  `ilvl_macc` smallint(3) NOT NULL DEFAULT '0',
  `dmgType` int(10) unsigned NOT NULL DEFAULT '0',
  `hit` tinyint(1) unsigned NOT NULL DEFAULT '1',
  `delay` int(10) NOT NULL DEFAULT '0',
  `dmg` int(10) unsigned NOT NULL DEFAULT '0',
  `unlock_points` smallint(5) NOT NULL DEFAULT '0',
  PRIMARY KEY (`itemId`)
) ENGINE=Aria TRANSACTIONAL=0 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci AVG_ROW_LENGTH=54 PACK_KEYS=1 CHECKSUM=1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `item_weapon`
--
-- ORDER BY:  `itemId`

LOCK TABLES `item_weapon` WRITE;
/*!40000 ALTER TABLE `item_weapon` DISABLE KEYS */;
INSERT INTO `item_weapon` VALUES (16385,'cesti',1,0,0,0,0,4,1,528,1,0);
INSERT INTO `item_weapon` VALUES (16386,'lizard_cesti',1,0,0,0,0,4,1,528,2,0);
INSERT INTO `item_weapon` VALUES (16387,'poison_cesti',1,0,0,0,0,4,1,528,3,0);
INSERT INTO `item_weapon` VALUES (16388,'himantes',1,0,0,0,0,4,1,528,4,0);
INSERT INTO `item_weapon` VALUES (16389,'coeurl_cesti',1,0,0,0,0,4,1,528,5,0);
INSERT INTO `item_weapon` VALUES (16390,'bronze_knuckles',1,0,0,0,0,4,1,576,2,0);
INSERT INTO `item_weapon` VALUES (16391,'brass_knuckles',1,0,0,0,0,4,1,576,4,0);
INSERT INTO `item_weapon` VALUES (16392,'metal_knuckles',1,0,0,0,0,4,1,576,6,0);
INSERT INTO `item_weapon` VALUES (16393,'mythril_knuckles',1,0,0,0,0,4,1,576,9,0);
INSERT INTO `item_weapon` VALUES (16394,'dst._knuckles',1,0,0,0,0,4,1,576,12,0);
INSERT INTO `item_weapon` VALUES (16395,'diamond_knuckles',1,0,0,0,0,4,1,576,17,0);
INSERT INTO `item_weapon` VALUES (16396,'koenigs_knuckles',1,0,0,0,0,4,1,576,19,0);
INSERT INTO `item_weapon` VALUES (16397,'behemoth_cesti',1,0,0,0,0,4,1,528,7,0);
INSERT INTO `item_weapon` VALUES (16398,'burning_cesti',1,0,0,0,0,4,1,520,3,0);
INSERT INTO `item_weapon` VALUES (16399,'katars',1,0,0,0,0,4,1,564,8,0);
INSERT INTO `item_weapon` VALUES (16400,'darksteel_katars',1,0,0,0,0,4,1,564,13,0);
INSERT INTO `item_weapon` VALUES (16401,'jamadhars',1,0,0,0,0,4,1,564,14,0);
INSERT INTO `item_weapon` VALUES (16403,'poison_katars',1,0,0,0,0,4,1,564,9,0);
INSERT INTO `item_weapon` VALUES (16404,'venom_katars',1,0,0,0,0,4,1,564,14,0);
INSERT INTO `item_weapon` VALUES (16405,'cat_baghnakhs',1,0,0,0,0,4,1,540,2,0);
INSERT INTO `item_weapon` VALUES (16406,'baghnakhs',1,0,0,0,0,4,1,540,6,0);
INSERT INTO `item_weapon` VALUES (16407,'brass_baghnakhs',1,0,0,0,0,4,1,540,4,0);
INSERT INTO `item_weapon` VALUES (16408,'rune_baghnakhs',1,0,0,0,0,4,1,540,13,0);
INSERT INTO `item_weapon` VALUES (16409,'lynx_baghnakhs',1,0,0,0,0,4,1,510,6,0);
INSERT INTO `item_weapon` VALUES (16410,'psn._baghnakhs',1,0,0,0,0,4,1,540,7,0);
INSERT INTO `item_weapon` VALUES (16411,'claws',1,0,0,0,0,4,1,546,7,0);
INSERT INTO `item_weapon` VALUES (16412,'mythril_claws',1,0,0,0,0,4,1,546,9,0);
INSERT INTO `item_weapon` VALUES (16413,'darksteel_claws',1,0,0,0,0,4,1,546,11,0);
INSERT INTO `item_weapon` VALUES (16414,'cermet_claws',1,0,0,0,0,4,1,531,11,0);
INSERT INTO `item_weapon` VALUES (16416,'dragon_claws',1,0,0,0,0,4,1,546,13,0);
INSERT INTO `item_weapon` VALUES (16417,'poison_claws',1,0,0,0,0,4,1,546,8,0);
INSERT INTO `item_weapon` VALUES (16418,'venom_claws',1,0,0,0,0,4,1,546,12,0);
INSERT INTO `item_weapon` VALUES (16419,'patas',1,0,0,0,0,4,1,576,14,0);
INSERT INTO `item_weapon` VALUES (16420,'bone_patas',1,0,0,0,0,4,1,576,16,0);
INSERT INTO `item_weapon` VALUES (16421,'gold_patas',1,0,0,0,0,4,1,602,18,0);
INSERT INTO `item_weapon` VALUES (16422,'tigerfangs',1,0,0,0,0,4,1,576,18,0);
INSERT INTO `item_weapon` VALUES (16423,'manoples',1,0,0,0,0,4,1,602,20,0);
INSERT INTO `item_weapon` VALUES (16425,'venom_claws_+1',1,0,0,0,0,4,1,541,13,0);
INSERT INTO `item_weapon` VALUES (16426,'avengers',1,0,0,0,0,4,1,576,18,0);
INSERT INTO `item_weapon` VALUES (16427,'lunaris_claws',1,0,0,0,0,4,1,576,26,0);
INSERT INTO `item_weapon` VALUES (16428,'afflictors',1,0,0,0,0,4,1,576,22,0);
INSERT INTO `item_weapon` VALUES (16429,'slc._baghnakhs',1,0,0,0,0,4,1,540,5,0);
INSERT INTO `item_weapon` VALUES (16430,'acid_claws',1,0,0,0,0,4,1,546,9,0);
INSERT INTO `item_weapon` VALUES (16431,'stun_claws',1,0,0,0,0,4,1,546,12,0);
INSERT INTO `item_weapon` VALUES (16432,'stun_jamadhars',1,0,0,0,0,4,1,564,15,0);
INSERT INTO `item_weapon` VALUES (16433,'lgn._knuckles',1,0,0,0,0,4,1,576,4,0);
INSERT INTO `item_weapon` VALUES (16434,'sonic_knuckles',1,0,0,0,0,4,1,566,6,0);
INSERT INTO `item_weapon` VALUES (16437,'metal_knuckles_+1',1,0,0,0,0,4,1,571,7,0);
INSERT INTO `item_weapon` VALUES (16438,'slc._baghnakhs_+1',1,0,0,0,0,4,1,535,6,0);
INSERT INTO `item_weapon` VALUES (16439,'poison_claws_+1',1,0,0,0,0,4,1,541,9,0);
INSERT INTO `item_weapon` VALUES (16440,'brz._knuckles_+1',1,0,0,0,0,4,1,571,3,0);
INSERT INTO `item_weapon` VALUES (16441,'brs._baghnakhs_+1',1,0,0,0,0,4,1,535,5,0);
INSERT INTO `item_weapon` VALUES (16442,'fsd._baghnakhs',1,0,0,0,0,4,1,546,3,0);
INSERT INTO `item_weapon` VALUES (16443,'fruit_punches',1,0,0,0,0,4,1,520,0,0);
INSERT INTO `item_weapon` VALUES (16444,'baghnakhs_+1',1,0,0,0,0,4,1,535,7,0);
INSERT INTO `item_weapon` VALUES (16445,'claws_+1',1,0,0,0,0,4,1,541,8,0);
INSERT INTO `item_weapon` VALUES (16446,'mtl._knuckles_+1',1,0,0,0,0,4,1,571,10,0);
INSERT INTO `item_weapon` VALUES (16447,'rusty_dagger',2,0,0,0,0,1,1,183,3,0);
INSERT INTO `item_weapon` VALUES (16448,'bronze_dagger',2,0,0,0,0,1,1,183,3,0);
INSERT INTO `item_weapon` VALUES (16449,'brass_dagger',2,0,0,0,0,1,1,183,5,0);
INSERT INTO `item_weapon` VALUES (16450,'dagger',2,0,0,0,0,1,1,183,7,0);
INSERT INTO `item_weapon` VALUES (16451,'mythril_dagger',2,0,0,0,0,1,1,183,10,0);
INSERT INTO `item_weapon` VALUES (16452,'misericorde',2,0,0,0,0,1,1,183,27,0);
INSERT INTO `item_weapon` VALUES (16453,'orichalcum_dagger',2,0,0,0,0,1,1,183,20,0);
INSERT INTO `item_weapon` VALUES (16454,'blind_dagger',2,0,0,0,0,1,1,188,4,0);
INSERT INTO `item_weapon` VALUES (16455,'baselard',2,0,0,0,0,1,1,186,8,0);
INSERT INTO `item_weapon` VALUES (16456,'mythril_baselard',2,0,0,0,0,1,1,186,13,0);
INSERT INTO `item_weapon` VALUES (16457,'dst._baselard',2,0,0,0,0,1,1,195,20,0);
INSERT INTO `item_weapon` VALUES (16458,'poison_baselard',2,0,0,0,0,1,1,191,8,0);
INSERT INTO `item_weapon` VALUES (16459,'acid_baselard',2,0,0,0,0,1,1,186,14,0);
INSERT INTO `item_weapon` VALUES (16460,'kris',2,0,0,0,0,1,1,192,11,0);
INSERT INTO `item_weapon` VALUES (16461,'adaman_kris',2,0,0,0,0,1,1,192,23,0);
INSERT INTO `item_weapon` VALUES (16463,'cmb.cst._dagger',2,0,0,0,0,1,1,192,15,0);
INSERT INTO `item_weapon` VALUES (16465,'bronze_knife',2,0,0,0,0,1,1,195,4,0);
INSERT INTO `item_weapon` VALUES (16466,'knife',2,0,0,0,0,1,1,195,8,0);
INSERT INTO `item_weapon` VALUES (16467,'mythril_knife',2,0,0,0,0,1,1,195,12,0);
INSERT INTO `item_weapon` VALUES (16468,'darksteel_knife',2,0,0,0,0,1,1,195,19,0);
INSERT INTO `item_weapon` VALUES (16469,'cermet_knife',2,0,0,0,0,1,1,186,20,0);
INSERT INTO `item_weapon` VALUES (16470,'gully',2,0,0,0,0,1,1,205,29,0);
INSERT INTO `item_weapon` VALUES (16471,'blind_knife',2,0,0,0,0,1,1,201,4,0);
INSERT INTO `item_weapon` VALUES (16472,'poison_knife',2,0,0,0,0,1,1,201,9,0);
INSERT INTO `item_weapon` VALUES (16473,'kukri',2,0,0,0,0,1,1,200,10,0);
INSERT INTO `item_weapon` VALUES (16475,'mythril_kukri',2,0,0,0,0,1,1,200,14,0);
INSERT INTO `item_weapon` VALUES (16476,'darksteel_kukri',2,0,0,0,0,1,1,200,22,0);
INSERT INTO `item_weapon` VALUES (16477,'cermet_kukri',2,0,0,0,0,1,1,194,22,0);
INSERT INTO `item_weapon` VALUES (16478,'poison_kukri',2,0,0,0,0,1,1,206,10,0);
INSERT INTO `item_weapon` VALUES (16479,'acid_kukri',2,0,0,0,0,1,1,200,14,0);
INSERT INTO `item_weapon` VALUES (16480,'thiefs_knife',2,0,0,0,0,1,1,194,28,0);
INSERT INTO `item_weapon` VALUES (16481,'yataghan_+1',2,0,0,0,0,1,1,194,36,0);
INSERT INTO `item_weapon` VALUES (16482,'onion_dagger',2,0,0,0,0,1,1,193,3,0);
INSERT INTO `item_weapon` VALUES (16483,'onion_knife',2,0,0,0,0,1,1,205,4,0);
INSERT INTO `item_weapon` VALUES (16484,'burglars_dagger',2,0,0,0,0,1,1,183,15,0);
INSERT INTO `item_weapon` VALUES (16485,'yataghan',2,0,0,0,0,1,1,201,35,0);
INSERT INTO `item_weapon` VALUES (16486,'beestinger',2,0,0,0,0,1,1,150,4,0);
INSERT INTO `item_weapon` VALUES (16487,'minstrels_dagger',2,0,0,0,0,1,1,183,14,0);
INSERT INTO `item_weapon` VALUES (16488,'nguul',2,0,0,0,0,1,1,195,22,0);
INSERT INTO `item_weapon` VALUES (16489,'poison_kukri_+1',2,0,0,0,0,1,1,200,11,0);
INSERT INTO `item_weapon` VALUES (16490,'blind_knife_+1',2,0,0,0,0,1,1,195,5,0);
INSERT INTO `item_weapon` VALUES (16491,'bronze_knife_+1',2,0,0,0,0,1,1,189,5,0);
INSERT INTO `item_weapon` VALUES (16492,'bronze_dagger_+1',2,0,0,0,0,1,1,178,4,0);
INSERT INTO `item_weapon` VALUES (16493,'blind_dagger_+1',2,0,0,0,0,1,1,183,5,0);
INSERT INTO `item_weapon` VALUES (16494,'corrosive_kukri',2,0,0,0,0,1,1,194,15,0);
INSERT INTO `item_weapon` VALUES (16495,'silence_dagger',2,0,0,0,0,1,1,188,6,0);
INSERT INTO `item_weapon` VALUES (16496,'poison_dagger',2,0,0,0,0,1,1,183,8,0);
INSERT INTO `item_weapon` VALUES (16497,'sleep_dagger',2,0,0,0,0,1,1,183,10,0);
INSERT INTO `item_weapon` VALUES (16498,'carabineer_dagger',2,0,0,0,0,1,1,186,26,0);
INSERT INTO `item_weapon` VALUES (16499,'venom_kris',2,0,0,0,0,1,1,220,20,0);
INSERT INTO `item_weapon` VALUES (16500,'aluh_jambiya',2,0,0,0,0,1,1,201,51,0);
INSERT INTO `item_weapon` VALUES (16501,'acid_knife',2,0,0,0,0,1,1,195,12,0);
INSERT INTO `item_weapon` VALUES (16502,'venom_knife',2,0,0,0,0,1,1,195,19,0);
INSERT INTO `item_weapon` VALUES (16503,'stun_knife',2,0,0,0,0,1,1,201,21,0);
INSERT INTO `item_weapon` VALUES (16504,'oynos_knife',2,0,0,0,0,1,1,186,40,0);
INSERT INTO `item_weapon` VALUES (16505,'venom_kukri',2,0,0,0,0,1,1,206,24,0);
INSERT INTO `item_weapon` VALUES (16506,'stun_kukri',2,0,0,0,0,1,1,212,26,0);
INSERT INTO `item_weapon` VALUES (16507,'venom_baselard',2,0,0,0,0,1,1,191,19,0);
INSERT INTO `item_weapon` VALUES (16508,'silence_dagger_+1',2,0,0,0,0,1,1,183,7,0);
INSERT INTO `item_weapon` VALUES (16509,'aspir_knife',2,0,0,0,0,1,1,201,5,0);
INSERT INTO `item_weapon` VALUES (16510,'vnm._baselard_+1',2,0,0,0,0,1,1,186,20,0);
INSERT INTO `item_weapon` VALUES (16511,'burnite_shell',2,0,0,0,0,1,1,207,9,0);
INSERT INTO `item_weapon` VALUES (16512,'bilbo',3,0,0,0,0,2,1,226,11,0);
INSERT INTO `item_weapon` VALUES (16513,'tuck',3,0,0,0,0,2,1,226,15,0);
INSERT INTO `item_weapon` VALUES (16514,'mailbreaker',3,0,0,0,0,1,1,226,30,0);
INSERT INTO `item_weapon` VALUES (16515,'colichemarde',3,0,0,0,0,2,1,226,31,0);
INSERT INTO `item_weapon` VALUES (16516,'jr.msk._tuck',3,0,0,0,0,2,1,226,21,0);
INSERT INTO `item_weapon` VALUES (16517,'degen',3,0,0,0,0,1,1,224,14,0);
INSERT INTO `item_weapon` VALUES (16518,'mythril_degen',3,0,0,0,0,1,1,224,20,0);
INSERT INTO `item_weapon` VALUES (16519,'schlaeger',3,0,0,0,0,2,1,247,32,0);
INSERT INTO `item_weapon` VALUES (16520,'verdun',3,0,0,0,0,1,1,224,36,0);
INSERT INTO `item_weapon` VALUES (16521,'rapier',3,0,0,0,0,1,1,224,33,0);
INSERT INTO `item_weapon` VALUES (16522,'flame_degen',3,0,0,0,0,1,1,224,22,0);
INSERT INTO `item_weapon` VALUES (16523,'holy_degen',3,0,0,0,0,1,1,224,24,0);
INSERT INTO `item_weapon` VALUES (16524,'fleuret',3,0,0,0,0,1,1,221,18,0);
INSERT INTO `item_weapon` VALUES (16525,'hornet_fleuret',3,0,0,0,0,1,1,227,34,0);
INSERT INTO `item_weapon` VALUES (16526,'schwert',3,0,0,0,0,2,1,221,32,0);
INSERT INTO `item_weapon` VALUES (16527,'epee',3,0,0,0,0,1,1,221,35,0);
INSERT INTO `item_weapon` VALUES (16528,'bloody_rapier',3,0,0,0,0,1,1,224,28,0);
INSERT INTO `item_weapon` VALUES (16529,'musketeers_sword',3,0,0,0,0,1,1,224,26,0);
INSERT INTO `item_weapon` VALUES (16530,'xiphos',3,0,0,0,0,2,1,228,8,0);
INSERT INTO `item_weapon` VALUES (16531,'brass_xiphos',3,0,0,0,0,2,1,228,12,0);
INSERT INTO `item_weapon` VALUES (16532,'gladius',3,0,0,0,0,2,1,228,17,0);
INSERT INTO `item_weapon` VALUES (16533,'ancient_sword',3,0,0,0,0,2,1,228,25,0);
INSERT INTO `item_weapon` VALUES (16534,'onion_sword',3,0,0,0,0,2,1,228,5,0);
INSERT INTO `item_weapon` VALUES (16535,'bronze_sword',3,0,0,0,0,2,1,231,6,0);
INSERT INTO `item_weapon` VALUES (16536,'iron_sword',3,0,0,0,0,2,1,231,14,0);
INSERT INTO `item_weapon` VALUES (16537,'mythril_sword',3,0,0,0,0,2,1,231,21,0);
INSERT INTO `item_weapon` VALUES (16538,'darksteel_sword',3,0,0,0,0,2,1,254,31,0);
INSERT INTO `item_weapon` VALUES (16539,'cermet_sword',3,0,0,0,0,2,1,220,32,0);
INSERT INTO `item_weapon` VALUES (16540,'tyrfing',3,0,0,0,0,2,1,236,49,0);
INSERT INTO `item_weapon` VALUES (16541,'jagdplaute',3,0,0,0,0,2,1,231,34,0);
INSERT INTO `item_weapon` VALUES (16542,'wing_sword',3,0,0,0,0,2,1,220,35,0);
INSERT INTO `item_weapon` VALUES (16543,'fire_sword',3,0,0,0,0,2,1,225,15,0);
INSERT INTO `item_weapon` VALUES (16544,'ryl.arc._sword',3,0,0,0,0,2,1,228,10,0);
INSERT INTO `item_weapon` VALUES (16545,'broadsword',3,0,0,0,0,2,1,233,19,0);
INSERT INTO `item_weapon` VALUES (16546,'katzbalger',3,0,0,0,0,2,1,233,34,0);
INSERT INTO `item_weapon` VALUES (16547,'anelace',3,0,0,0,0,2,1,233,39,0);
INSERT INTO `item_weapon` VALUES (16548,'coral_sword',3,0,0,0,0,2,1,233,36,0);
INSERT INTO `item_weapon` VALUES (16549,'divine_sword',3,0,0,0,0,2,1,233,23,0);
INSERT INTO `item_weapon` VALUES (16550,'hallowed_sword',3,0,0,0,0,2,1,233,23,0);
INSERT INTO `item_weapon` VALUES (16551,'sapara',3,0,0,0,0,2,1,236,9,0);
INSERT INTO `item_weapon` VALUES (16552,'scimitar',3,0,0,0,0,2,1,236,13,0);
INSERT INTO `item_weapon` VALUES (16553,'tulwar',3,0,0,0,0,2,1,236,23,0);
INSERT INTO `item_weapon` VALUES (16554,'hanger',3,0,0,0,0,2,1,225,34,0);
INSERT INTO `item_weapon` VALUES (16555,'ridill',3,0,0,0,0,2,3,236,40,0);
INSERT INTO `item_weapon` VALUES (16556,'bloody_blade',3,0,0,0,0,2,1,247,35,0);
INSERT INTO `item_weapon` VALUES (16557,'msk.cmd._falchion',3,0,0,0,0,2,1,236,36,0);
INSERT INTO `item_weapon` VALUES (16558,'falchion',3,0,0,0,0,2,1,236,28,0);
INSERT INTO `item_weapon` VALUES (16559,'darksteel_falchion',3,0,0,0,0,2,1,260,36,0);
INSERT INTO `item_weapon` VALUES (16560,'cutlass',3,0,0,0,0,2,1,236,37,0);
INSERT INTO `item_weapon` VALUES (16562,'platinum_cutlass',3,0,0,0,0,2,1,236,37,0);
INSERT INTO `item_weapon` VALUES (16563,'rune_blade',3,0,0,0,0,2,1,236,39,0);
INSERT INTO `item_weapon` VALUES (16564,'flame_blade',3,0,0,0,0,2,1,236,30,0);
INSERT INTO `item_weapon` VALUES (16565,'spatha',3,0,0,0,0,2,1,240,11,0);
INSERT INTO `item_weapon` VALUES (16566,'longsword',3,0,0,0,0,2,1,240,16,0);
INSERT INTO `item_weapon` VALUES (16567,'knights_sword',3,0,0,0,0,2,1,240,31,0);
INSERT INTO `item_weapon` VALUES (16568,'saber',3,0,0,0,0,2,1,240,36,0);
INSERT INTO `item_weapon` VALUES (16569,'gold_sword',3,0,0,0,0,2,1,240,38,0);
INSERT INTO `item_weapon` VALUES (16571,'t.k._army_sword',3,0,0,0,0,2,1,240,32,0);
INSERT INTO `item_weapon` VALUES (16572,'bee_spatha',3,0,0,0,0,2,1,233,13,0);
INSERT INTO `item_weapon` VALUES (16575,'curtana',3,0,0,0,0,2,1,236,1,0);
INSERT INTO `item_weapon` VALUES (16576,'hunting_sword',3,0,0,0,0,2,1,264,27,0);
INSERT INTO `item_weapon` VALUES (16577,'bastard_sword',3,0,0,0,0,2,1,264,43,0);
INSERT INTO `item_weapon` VALUES (16578,'espadon',3,0,0,0,0,2,1,264,43,0);
INSERT INTO `item_weapon` VALUES (16579,'kaskara',3,0,0,0,0,2,1,264,44,0);
INSERT INTO `item_weapon` VALUES (16580,'bloodsword',3,0,0,0,0,2,1,290,44,0);
INSERT INTO `item_weapon` VALUES (16581,'holy_sword',3,0,0,0,0,2,1,225,22,0);
INSERT INTO `item_weapon` VALUES (16582,'vetala_sword',3,0,0,0,0,2,1,231,48,0);
INSERT INTO `item_weapon` VALUES (16583,'claymore',4,0,0,0,0,2,1,444,22,0);
INSERT INTO `item_weapon` VALUES (16584,'mythril_claymore',4,0,0,0,0,2,1,444,46,0);
INSERT INTO `item_weapon` VALUES (16585,'dst._claymore',4,0,0,0,0,2,1,489,71,0);
INSERT INTO `item_weapon` VALUES (16586,'adaman_claymore',4,0,0,0,0,2,1,444,75,0);
INSERT INTO `item_weapon` VALUES (16587,'gold_algol',4,0,0,0,0,2,1,489,84,0);
INSERT INTO `item_weapon` VALUES (16588,'flame_claymore',4,0,0,0,0,2,1,444,26,0);
INSERT INTO `item_weapon` VALUES (16589,'two-hand._sword',4,0,0,0,0,2,1,456,35,0);
INSERT INTO `item_weapon` VALUES (16590,'greatsword',4,0,0,0,0,2,1,456,55,0);
INSERT INTO `item_weapon` VALUES (16591,'zweihander',4,0,0,0,0,2,1,456,76,0);
INSERT INTO `item_weapon` VALUES (16592,'gigant_sword',4,0,0,0,0,2,1,456,81,0);
INSERT INTO `item_weapon` VALUES (16593,'plain_sword',4,0,0,0,0,2,1,456,35,0);
INSERT INTO `item_weapon` VALUES (16594,'inferno_sword',4,0,0,0,0,2,1,456,40,0);
INSERT INTO `item_weapon` VALUES (16595,'ram-dao',4,0,0,0,0,2,1,480,78,0);
INSERT INTO `item_weapon` VALUES (16596,'flamberge',4,0,0,0,0,2,1,480,80,0);
INSERT INTO `item_weapon` VALUES (16597,'nagan',4,0,0,0,0,2,1,480,84,0);
INSERT INTO `item_weapon` VALUES (16598,'gold_algol_+1',4,0,0,0,0,2,1,474,85,0);
INSERT INTO `item_weapon` VALUES (16599,'ryl.grd._sword',4,0,0,0,0,2,1,466,75,0);
INSERT INTO `item_weapon` VALUES (16600,'wax_sword',3,0,0,0,0,2,1,225,6,0);
INSERT INTO `item_weapon` VALUES (16601,'ryl.swd._blade',4,0,0,0,0,2,1,480,56,0);
INSERT INTO `item_weapon` VALUES (16602,'perdu_sword',4,0,0,0,0,2,1,456,80,0);
INSERT INTO `item_weapon` VALUES (16603,'halo_claymore',4,0,0,0,0,2,1,444,46,0);
INSERT INTO `item_weapon` VALUES (16604,'save_the_queen',3,0,0,0,0,2,1,240,40,0);
INSERT INTO `item_weapon` VALUES (16605,'enhancing_sword',3,0,0,0,0,2,1,240,40,0);
INSERT INTO `item_weapon` VALUES (16606,'rusty_greatsword',4,0,0,0,0,2,1,456,14,0);
INSERT INTO `item_weapon` VALUES (16607,'chaosbringer',4,0,0,0,0,2,1,666,3,0);
INSERT INTO `item_weapon` VALUES (16608,'gladiator',3,0,0,0,0,2,1,222,18,0);
INSERT INTO `item_weapon` VALUES (16609,'bloody_sword',3,0,0,0,0,2,1,272,42,0);
INSERT INTO `item_weapon` VALUES (16610,'wax_sword_+1',3,0,0,0,0,2,1,218,7,0);
INSERT INTO `item_weapon` VALUES (16611,'bee_spatha_+1',3,0,0,0,0,2,1,227,14,0);
INSERT INTO `item_weapon` VALUES (16612,'saber_+1',3,0,0,0,0,2,1,233,37,0);
INSERT INTO `item_weapon` VALUES (16613,'spirit_sword',3,0,0,0,0,2,1,225,22,0);
INSERT INTO `item_weapon` VALUES (16614,'knife_+1',2,0,0,0,0,1,1,189,9,0);
INSERT INTO `item_weapon` VALUES (16615,'falchion_+1',3,0,0,0,0,2,1,229,29,0);
INSERT INTO `item_weapon` VALUES (16616,'zweihander_+1',4,0,0,0,0,2,1,443,77,0);
INSERT INTO `item_weapon` VALUES (16617,'tuck_+1',3,0,0,0,0,2,1,220,16,0);
INSERT INTO `item_weapon` VALUES (16618,'mailbreaker_+1',3,0,0,0,0,1,1,220,31,0);
INSERT INTO `item_weapon` VALUES (16619,'epee_+1',3,0,0,0,0,1,1,215,36,0);
INSERT INTO `item_weapon` VALUES (16620,'mermans_sword',3,0,0,0,0,2,1,227,37,0);
INSERT INTO `item_weapon` VALUES (16621,'flame_sword',3,0,0,0,0,2,1,218,16,0);
INSERT INTO `item_weapon` VALUES (16622,'judges_sword',4,0,0,0,0,2,1,999,99,0);
INSERT INTO `item_weapon` VALUES (16623,'bronze_sword_+1',3,0,0,0,0,2,1,225,7,0);
INSERT INTO `item_weapon` VALUES (16624,'xiphos_+1',3,0,0,0,0,2,1,222,9,0);
INSERT INTO `item_weapon` VALUES (16625,'scimitar_+1',3,0,0,0,0,2,1,230,14,0);
INSERT INTO `item_weapon` VALUES (16626,'iron_sword_+1',3,0,0,0,0,2,1,225,15,0);
INSERT INTO `item_weapon` VALUES (16627,'spatha_+1',3,0,0,0,0,2,1,233,12,0);
INSERT INTO `item_weapon` VALUES (16628,'longsword_+1',3,0,0,0,0,2,1,233,17,0);
INSERT INTO `item_weapon` VALUES (16629,'small_sword',3,0,0,0,0,2,1,226,13,0);
INSERT INTO `item_weapon` VALUES (16630,'striker_sword',3,0,0,0,0,2,1,234,54,0);
INSERT INTO `item_weapon` VALUES (16631,'kaiser_sword',3,0,0,0,0,2,1,228,15,0);
INSERT INTO `item_weapon` VALUES (16632,'bilbo_+1',3,0,0,0,0,2,1,220,12,0);
INSERT INTO `item_weapon` VALUES (16633,'degen_+1',3,0,0,0,0,1,1,218,15,0);
INSERT INTO `item_weapon` VALUES (16634,'broadsword_+1',3,0,0,0,0,2,1,227,20,0);
INSERT INTO `item_weapon` VALUES (16635,'mythril_sword_+1',3,0,0,0,0,2,1,225,22,0);
INSERT INTO `item_weapon` VALUES (16636,'tulwar_+1',3,0,0,0,0,2,1,230,24,0);
INSERT INTO `item_weapon` VALUES (16637,'deathbringer',4,0,0,0,0,2,1,466,20,0);
INSERT INTO `item_weapon` VALUES (16638,'claymore_+1',4,0,0,0,0,2,1,431,23,0);
INSERT INTO `item_weapon` VALUES (16639,'fine_claymore',4,0,0,0,0,2,1,431,47,0);
INSERT INTO `item_weapon` VALUES (16640,'bronze_axe',5,0,0,0,0,2,1,276,8,0);
INSERT INTO `item_weapon` VALUES (16641,'brass_axe',5,0,0,0,0,2,1,276,12,0);
INSERT INTO `item_weapon` VALUES (16642,'bone_axe',5,0,0,0,0,2,1,276,16,0);
INSERT INTO `item_weapon` VALUES (16643,'battleaxe',5,0,0,0,0,2,1,276,20,0);
INSERT INTO `item_weapon` VALUES (16644,'mythril_axe',5,0,0,0,0,2,1,276,29,0);
INSERT INTO `item_weapon` VALUES (16645,'darksteel_axe',5,0,0,0,0,2,1,289,42,0);
INSERT INTO `item_weapon` VALUES (16646,'bronze_axe_+1',5,0,0,0,0,2,1,268,9,0);
INSERT INTO `item_weapon` VALUES (16647,'rune_axe',5,0,0,0,0,2,1,276,45,0);
INSERT INTO `item_weapon` VALUES (16648,'legionnaires_axe',5,0,0,0,0,2,1,276,13,0);
INSERT INTO `item_weapon` VALUES (16649,'bone_pick',5,0,0,0,0,2,1,312,18,0);
INSERT INTO `item_weapon` VALUES (16650,'war_pick',5,0,0,0,0,2,1,312,26,0);
INSERT INTO `item_weapon` VALUES (16651,'mythril_pick',5,0,0,0,0,2,1,312,39,0);
INSERT INTO `item_weapon` VALUES (16652,'darksteel_pick',5,0,0,0,0,2,1,312,43,0);
INSERT INTO `item_weapon` VALUES (16653,'nadziak',5,0,0,0,0,2,1,312,46,0);
INSERT INTO `item_weapon` VALUES (16654,'glyph_axe',5,0,0,0,0,2,1,276,57,0);
INSERT INTO `item_weapon` VALUES (16655,'rusty_pick',5,0,0,0,0,2,1,321,22,0);
INSERT INTO `item_weapon` VALUES (16656,'orcish_axe',5,0,0,0,0,2,1,288,10,0);
INSERT INTO `item_weapon` VALUES (16657,'tabar',5,0,0,0,0,2,1,288,34,0);
INSERT INTO `item_weapon` VALUES (16658,'darksteel_tabar',5,0,0,0,0,2,1,296,45,0);
INSERT INTO `item_weapon` VALUES (16659,'tabarzin',5,0,0,0,0,2,1,288,49,0);
INSERT INTO `item_weapon` VALUES (16660,'doom_tabar',5,0,0,0,0,2,1,288,51,0);
INSERT INTO `item_weapon` VALUES (16661,'brass_axe_+1',5,0,0,0,0,2,1,268,13,0);
INSERT INTO `item_weapon` VALUES (16662,'doom_tabar_+1',5,0,0,0,0,2,1,280,52,0);
INSERT INTO `item_weapon` VALUES (16663,'battleaxe_+1',5,0,0,0,0,2,1,268,21,0);
INSERT INTO `item_weapon` VALUES (16664,'war_pick_+1',5,0,0,0,0,2,1,303,27,0);
INSERT INTO `item_weapon` VALUES (16665,'mythril_axe_+1',5,0,0,0,0,2,1,268,30,0);
INSERT INTO `item_weapon` VALUES (16666,'bone_axe_+1',5,0,0,0,0,2,1,268,17,0);
INSERT INTO `item_weapon` VALUES (16667,'light_axe',5,0,0,0,0,2,1,260,14,0);
INSERT INTO `item_weapon` VALUES (16668,'bone_pick_+1',5,0,0,0,0,2,1,303,19,0);
INSERT INTO `item_weapon` VALUES (16669,'cmb.cst._axe',5,0,0,0,0,2,1,280,33,0);
INSERT INTO `item_weapon` VALUES (16670,'mythril_pick_+1',5,0,0,0,0,2,1,303,40,0);
INSERT INTO `item_weapon` VALUES (16671,'tabar_+1',5,0,0,0,0,2,1,280,35,0);
INSERT INTO `item_weapon` VALUES (16672,'tigerhunter',5,0,0,0,0,2,1,276,22,0);
INSERT INTO `item_weapon` VALUES (16673,'warriors_axe',5,0,0,0,0,2,1,276,25,0);
INSERT INTO `item_weapon` VALUES (16674,'emeth_pick',5,0,0,0,0,2,1,312,31,0);
INSERT INTO `item_weapon` VALUES (16675,'storm_axe',5,0,0,0,0,2,1,276,32,0);
INSERT INTO `item_weapon` VALUES (16676,'viking_axe',5,0,0,0,0,2,1,276,36,0);
INSERT INTO `item_weapon` VALUES (16677,'darksteel_axe_+1',5,0,0,0,0,2,1,281,43,0);
INSERT INTO `item_weapon` VALUES (16678,'razor_axe',5,0,0,0,0,2,1,276,31,0);
INSERT INTO `item_weapon` VALUES (16679,'wrath_tabar',5,0,0,0,0,2,1,316,45,0);
INSERT INTO `item_weapon` VALUES (16680,'barbaroi_axe',5,0,0,0,0,2,1,288,32,0);
INSERT INTO `item_weapon` VALUES (16681,'gerwitzs_axe',5,0,0,0,0,2,1,624,19,0);
INSERT INTO `item_weapon` VALUES (16682,'darksteel_pick_+1',5,0,0,0,0,2,1,303,44,0);
INSERT INTO `item_weapon` VALUES (16683,'dst._tabar_+1',5,0,0,0,0,2,1,288,46,0);
INSERT INTO `item_weapon` VALUES (16684,'kabrakans_axe',5,0,0,0,0,2,1,288,42,0);
INSERT INTO `item_weapon` VALUES (16685,'nadziak_+1',5,0,0,0,0,2,1,303,47,0);
INSERT INTO `item_weapon` VALUES (16686,'arcanabane',5,0,0,0,0,2,1,276,39,0);
INSERT INTO `item_weapon` VALUES (16687,'platoon_axe',5,0,0,0,0,2,1,276,19,0);
INSERT INTO `item_weapon` VALUES (16688,'mythril_claws_+1',1,0,0,0,0,4,1,541,10,0);
INSERT INTO `item_weapon` VALUES (16689,'brass_knuckles_+1',1,0,0,0,0,4,1,571,5,0);
INSERT INTO `item_weapon` VALUES (16690,'cesti_+1',1,0,0,0,0,4,1,523,2,0);
INSERT INTO `item_weapon` VALUES (16691,'ryl.arc._cesti',1,0,0,0,0,4,1,523,2,0);
INSERT INTO `item_weapon` VALUES (16692,'psn._baghnakhs_+1',1,0,0,0,0,4,1,537,8,0);
INSERT INTO `item_weapon` VALUES (16693,'poison_katars_+1',1,0,0,0,0,4,1,561,10,0);
INSERT INTO `item_weapon` VALUES (16694,'tct.mag._hooks',1,0,0,0,0,4,1,571,15,0);
INSERT INTO `item_weapon` VALUES (16695,'katars_+1',1,0,0,0,0,4,1,555,9,0);
INSERT INTO `item_weapon` VALUES (16696,'patas_+1',1,0,0,0,0,4,1,566,15,0);
INSERT INTO `item_weapon` VALUES (16697,'dst._claws_+1',1,0,0,0,0,4,1,537,12,0);
INSERT INTO `item_weapon` VALUES (16698,'dst._knuckles_+1',1,0,0,0,0,4,1,566,13,0);
INSERT INTO `item_weapon` VALUES (16699,'himantes_+1',1,0,0,0,0,4,1,520,5,0);
INSERT INTO `item_weapon` VALUES (16700,'poison_cesti_+1',1,0,0,0,0,4,1,520,4,0);
INSERT INTO `item_weapon` VALUES (16701,'strike_baghnakhs',1,0,0,0,0,4,1,522,5,0);
INSERT INTO `item_weapon` VALUES (16702,'cougar_baghnakhs',1,0,0,0,0,4,1,531,6,0);
INSERT INTO `item_weapon` VALUES (16703,'impact_knuckles',1,0,0,0,0,4,1,566,8,0);
INSERT INTO `item_weapon` VALUES (16704,'butterfly_axe',6,0,0,0,0,2,1,504,19,0);
INSERT INTO `item_weapon` VALUES (16705,'greataxe',6,0,0,0,0,2,1,504,30,0);
INSERT INTO `item_weapon` VALUES (16706,'heavy_axe',6,0,0,0,0,2,1,504,52,0);
INSERT INTO `item_weapon` VALUES (16707,'bhuj',6,0,0,0,0,2,1,504,89,0);
INSERT INTO `item_weapon` VALUES (16708,'horror_voulge',6,0,0,0,0,2,1,489,60,0);
INSERT INTO `item_weapon` VALUES (16709,'inferno_axe',6,0,0,0,0,2,1,504,23,0);
INSERT INTO `item_weapon` VALUES (16710,'gigant_axe',6,0,0,0,0,2,1,519,75,0);
INSERT INTO `item_weapon` VALUES (16711,'demons_axe',6,0,0,0,0,2,1,504,82,0);
INSERT INTO `item_weapon` VALUES (16712,'centurions_axe',6,0,0,0,0,2,1,504,48,0);
INSERT INTO `item_weapon` VALUES (16713,'hellfire_axe',6,0,0,0,0,2,1,489,24,0);
INSERT INTO `item_weapon` VALUES (16714,'neckchopper',6,0,0,0,0,2,1,489,39,0);
INSERT INTO `item_weapon` VALUES (16716,'butterfly_axe_+1',6,0,0,0,0,2,1,489,20,0);
INSERT INTO `item_weapon` VALUES (16717,'greataxe_+1',6,0,0,0,0,2,1,489,31,0);
INSERT INTO `item_weapon` VALUES (16718,'heavy_axe_+1',6,0,0,0,0,2,1,489,53,0);
INSERT INTO `item_weapon` VALUES (16719,'moth_axe',6,0,0,0,0,2,1,480,32,0);
INSERT INTO `item_weapon` VALUES (16720,'plantbane',6,0,0,0,0,2,1,504,43,0);
INSERT INTO `item_weapon` VALUES (16721,'huge_moth_axe',6,0,0,0,0,2,1,504,59,0);
INSERT INTO `item_weapon` VALUES (16722,'heavy_moth_axe',6,0,0,0,0,2,1,504,65,0);
INSERT INTO `item_weapon` VALUES (16723,'executioner',6,0,0,0,0,2,1,504,77,0);
INSERT INTO `item_weapon` VALUES (16724,'heavy_dst._axe',6,0,0,0,0,2,1,529,85,0);
INSERT INTO `item_weapon` VALUES (16725,'massive_dst._axe',6,0,0,0,0,2,1,514,86,0);
INSERT INTO `item_weapon` VALUES (16726,'forsetis_axe',6,0,0,0,0,2,1,489,78,0);
INSERT INTO `item_weapon` VALUES (16727,'eisentaenzer',6,0,0,0,0,2,1,482,67,0);
INSERT INTO `item_weapon` VALUES (16728,'schwarz_axt',6,0,0,0,0,2,1,504,80,0);
INSERT INTO `item_weapon` VALUES (16729,'berserkers_axe',6,0,0,0,0,2,1,504,95,0);
INSERT INTO `item_weapon` VALUES (16730,'colossal_axe',6,0,0,0,0,2,1,519,83,0);
INSERT INTO `item_weapon` VALUES (16731,'colossal_axe_+1',6,0,0,0,0,2,1,504,84,0);
INSERT INTO `item_weapon` VALUES (16732,'bas._greataxe',6,0,0,0,0,2,1,489,49,0);
INSERT INTO `item_weapon` VALUES (16733,'republic_greataxe',6,0,0,0,0,2,1,474,50,0);
INSERT INTO `item_weapon` VALUES (16734,'pendragon_axe',6,0,0,0,0,2,1,504,89,0);
INSERT INTO `item_weapon` VALUES (16735,'axe_of_trials',6,0,0,0,0,2,1,504,87,300);
INSERT INTO `item_weapon` VALUES (16736,'dagger_+1',2,0,0,0,0,1,1,178,8,0);
INSERT INTO `item_weapon` VALUES (16737,'baselard_+1',2,0,0,0,0,1,1,181,9,0);
INSERT INTO `item_weapon` VALUES (16738,'mythril_dagger_+1',2,0,0,0,0,1,1,178,11,0);
INSERT INTO `item_weapon` VALUES (16739,'mythril_knife_+1',2,0,0,0,0,1,1,190,13,0);
INSERT INTO `item_weapon` VALUES (16740,'brass_dagger_+1',2,0,0,0,0,1,1,178,6,0);
INSERT INTO `item_weapon` VALUES (16741,'poison_dagger_+1',2,0,0,0,0,1,1,178,9,0);
INSERT INTO `item_weapon` VALUES (16742,'poison_knife_+1',2,0,0,0,0,1,1,195,10,0);
INSERT INTO `item_weapon` VALUES (16743,'python_baselard',2,0,0,0,0,1,1,186,9,0);
INSERT INTO `item_weapon` VALUES (16744,'ryl.sqr._dagger',2,0,0,0,0,1,1,181,12,0);
INSERT INTO `item_weapon` VALUES (16745,'decurions_dagger',2,0,0,0,0,1,1,178,10,0);
INSERT INTO `item_weapon` VALUES (16746,'mercenarys_knife',2,0,0,0,0,1,1,190,11,0);
INSERT INTO `item_weapon` VALUES (16747,'mrc.cpt._kukri',2,0,0,0,0,1,1,194,13,0);
INSERT INTO `item_weapon` VALUES (16748,'kukri_+1',2,0,0,0,0,1,1,194,11,0);
INSERT INTO `item_weapon` VALUES (16749,'kris_+1',2,0,0,0,0,1,1,187,12,0);
INSERT INTO `item_weapon` VALUES (16750,'mythril_kukri_+1',2,0,0,0,0,1,1,194,15,0);
INSERT INTO `item_weapon` VALUES (16751,'dst._knife_+1',2,0,0,0,0,1,1,190,20,0);
INSERT INTO `item_weapon` VALUES (16752,'fine_baselard',2,0,0,0,0,1,1,181,14,0);
INSERT INTO `item_weapon` VALUES (16753,'ceremonial_dagger',2,0,0,0,0,1,1,183,1,0);
INSERT INTO `item_weapon` VALUES (16754,'parrying_knife',2,0,0,0,0,1,1,195,11,0);
INSERT INTO `item_weapon` VALUES (16755,'archers_knife',2,0,0,0,0,1,1,195,11,0);
INSERT INTO `item_weapon` VALUES (16756,'leste_jambiya',2,0,0,0,0,1,1,201,36,0);
INSERT INTO `item_weapon` VALUES (16757,'corsairs_knife',2,0,0,0,0,1,1,206,21,0);
INSERT INTO `item_weapon` VALUES (16758,'dst._baselard_+1',2,0,0,0,0,1,1,190,21,0);
INSERT INTO `item_weapon` VALUES (16759,'darksteel_kris',2,0,0,0,0,1,1,202,22,0);
INSERT INTO `item_weapon` VALUES (16760,'darksteel_kris_+1',2,0,0,0,0,1,1,196,23,0);
INSERT INTO `item_weapon` VALUES (16761,'venom_kris_+1',2,0,0,0,0,1,1,202,21,0);
INSERT INTO `item_weapon` VALUES (16762,'venom_knife_+1',2,0,0,0,0,1,1,190,20,0);
INSERT INTO `item_weapon` VALUES (16763,'darksteel_kukri_+1',2,0,0,0,0,1,1,194,23,0);
INSERT INTO `item_weapon` VALUES (16764,'marauders_knife',2,0,0,0,0,1,1,195,15,0);
INSERT INTO `item_weapon` VALUES (16765,'lust_dagger',2,0,0,0,0,1,1,201,20,0);
INSERT INTO `item_weapon` VALUES (16766,'paper_knife',2,0,0,0,0,1,1,195,15,0);
INSERT INTO `item_weapon` VALUES (16767,'triple_dagger',2,0,0,0,0,1,1,183,13,0);
INSERT INTO `item_weapon` VALUES (16768,'bronze_zaghnal',7,0,0,0,0,2,1,480,14,0);
INSERT INTO `item_weapon` VALUES (16769,'brass_zaghnal',7,0,0,0,0,2,1,480,25,0);
INSERT INTO `item_weapon` VALUES (16770,'zaghnal',7,0,0,0,0,2,1,480,35,0);
INSERT INTO `item_weapon` VALUES (16771,'falcastra',7,0,0,0,0,2,1,466,66,0);
INSERT INTO `item_weapon` VALUES (16772,'brass_zaghnal_+1',7,0,0,0,0,2,1,470,26,0);
INSERT INTO `item_weapon` VALUES (16773,'cruel_scythe',7,0,0,0,0,2,1,513,40,0);
INSERT INTO `item_weapon` VALUES (16774,'scythe',7,0,0,0,0,2,1,528,38,0);
INSERT INTO `item_weapon` VALUES (16775,'mythril_scythe',7,0,0,0,0,2,1,528,64,0);
INSERT INTO `item_weapon` VALUES (16776,'mrc.cpt._scythe',7,0,0,0,0,2,1,528,51,0);
INSERT INTO `item_weapon` VALUES (16777,'death_scythe',7,0,0,0,0,2,1,528,97,0);
INSERT INTO `item_weapon` VALUES (16778,'brz._zaghnal_+1',7,0,0,0,0,2,1,470,15,0);
INSERT INTO `item_weapon` VALUES (16779,'zaghnal_+1',7,0,0,0,0,2,1,470,36,0);
INSERT INTO `item_weapon` VALUES (16780,'lgn._scythe',7,0,0,0,0,2,1,495,27,0);
INSERT INTO `item_weapon` VALUES (16781,'scythe_+1',7,0,0,0,0,2,1,513,39,0);
INSERT INTO `item_weapon` VALUES (16782,'mythril_scythe_+1',7,0,0,0,0,2,1,513,65,0);
INSERT INTO `item_weapon` VALUES (16783,'plantreaper',7,0,0,0,0,2,1,480,30,0);
INSERT INTO `item_weapon` VALUES (16784,'frostreaper',7,0,0,0,0,2,1,480,42,0);
INSERT INTO `item_weapon` VALUES (16785,'harvester',7,0,0,0,0,2,1,480,53,0);
INSERT INTO `item_weapon` VALUES (16786,'brb._scythe',7,0,0,0,0,2,1,528,76,0);
INSERT INTO `item_weapon` VALUES (16787,'demonslicer',7,0,0,0,0,2,1,480,74,0);
INSERT INTO `item_weapon` VALUES (16788,'vassagos_scythe',7,0,0,0,0,2,1,528,84,0);
INSERT INTO `item_weapon` VALUES (16789,'darksteel_scythe',7,0,0,0,0,2,1,528,89,0);
INSERT INTO `item_weapon` VALUES (16790,'dst._scythe_+1',7,0,0,0,0,2,1,513,90,0);
INSERT INTO `item_weapon` VALUES (16791,'death_scythe_+1',7,0,0,0,0,2,1,513,98,0);
INSERT INTO `item_weapon` VALUES (16792,'goshishos_scythe',7,0,0,0,0,2,1,480,80,0);
INSERT INTO `item_weapon` VALUES (16793,'scythe_of_trials',7,0,0,0,0,2,1,480,82,300);
INSERT INTO `item_weapon` VALUES (16794,'bone_scythe',7,0,0,0,0,2,1,502,78,0);
INSERT INTO `item_weapon` VALUES (16795,'bone_scythe_+1',7,0,0,0,0,2,1,489,79,0);
INSERT INTO `item_weapon` VALUES (16796,'mythril_zaghnal',7,0,0,0,0,2,1,480,58,0);
INSERT INTO `item_weapon` VALUES (16797,'mythril_zaghnal_+1',7,0,0,0,0,2,1,466,59,0);
INSERT INTO `item_weapon` VALUES (16798,'raven_scythe',7,0,0,0,0,2,1,528,68,0);
INSERT INTO `item_weapon` VALUES (16799,'snr.msk._scythe',7,0,0,0,0,2,1,480,83,0);
INSERT INTO `item_weapon` VALUES (16800,'knights_sword_+1',3,0,0,0,0,2,1,233,32,0);
INSERT INTO `item_weapon` VALUES (16801,'sapara_+1',3,0,0,0,0,2,1,230,10,0);
INSERT INTO `item_weapon` VALUES (16802,'brass_xiphos_+1',3,0,0,0,0,2,1,222,13,0);
INSERT INTO `item_weapon` VALUES (16803,'fleuret_+1',3,0,0,0,0,1,1,215,19,0);
INSERT INTO `item_weapon` VALUES (16804,'flame_blade_+1',3,0,0,0,0,2,1,230,31,0);
INSERT INTO `item_weapon` VALUES (16805,'ryl.grd._fleuret',3,0,0,0,0,1,1,215,33,0);
INSERT INTO `item_weapon` VALUES (16806,'centurions_sword',3,0,0,0,0,2,1,225,19,0);
INSERT INTO `item_weapon` VALUES (16807,'cmb.cst._scimitar',3,0,0,0,0,2,1,229,26,0);
INSERT INTO `item_weapon` VALUES (16808,'wis.wiz._bilbo',3,0,0,0,0,2,1,226,28,0);
INSERT INTO `item_weapon` VALUES (16809,'wis.wiz._anelace',3,0,0,0,0,2,1,226,34,0);
INSERT INTO `item_weapon` VALUES (16810,'tct.mag._espadon',3,0,0,0,0,2,1,257,38,0);
INSERT INTO `item_weapon` VALUES (16811,'dst._sword_+1',3,0,0,0,0,2,1,242,32,0);
INSERT INTO `item_weapon` VALUES (16812,'war_sword',3,0,0,0,0,2,1,257,28,0);
INSERT INTO `item_weapon` VALUES (16813,'schlaeger_+1',3,0,0,0,0,2,1,235,33,0);
INSERT INTO `item_weapon` VALUES (16814,'crescent_sword',3,0,0,0,0,2,1,248,37,0);
INSERT INTO `item_weapon` VALUES (16815,'mythril_degen_+1',3,0,0,0,0,1,1,218,21,0);
INSERT INTO `item_weapon` VALUES (16816,'holy_sword_+1',3,0,0,0,0,2,1,219,23,0);
INSERT INTO `item_weapon` VALUES (16817,'holy_degen_+1',3,0,0,0,0,1,1,218,25,0);
INSERT INTO `item_weapon` VALUES (16818,'san_dorian_sword',3,0,0,0,0,2,1,250,20,0);
INSERT INTO `item_weapon` VALUES (16819,'mithran_scimitar',3,0,0,0,0,2,1,236,19,0);
INSERT INTO `item_weapon` VALUES (16820,'strider_sword',3,0,0,0,0,2,1,231,19,0);
INSERT INTO `item_weapon` VALUES (16821,'duel_rapier',3,0,0,0,0,1,1,224,23,0);
INSERT INTO `item_weapon` VALUES (16822,'crimson_blade',3,0,0,0,0,2,1,231,28,0);
INSERT INTO `item_weapon` VALUES (16823,'flame_degen_+1',3,0,0,0,0,1,1,218,23,0);
INSERT INTO `item_weapon` VALUES (16824,'carnage_rapier',3,0,0,0,0,1,1,218,29,0);
INSERT INTO `item_weapon` VALUES (16825,'cermet_sword_+1',3,0,0,0,0,2,1,213,33,0);
INSERT INTO `item_weapon` VALUES (16826,'divine_sword_+1',3,0,0,0,0,2,1,227,24,0);
INSERT INTO `item_weapon` VALUES (16827,'carnage_blade',3,0,0,0,0,2,1,236,36,0);
INSERT INTO `item_weapon` VALUES (16828,'bastard_sword_+1',3,0,0,0,0,2,1,258,44,0);
INSERT INTO `item_weapon` VALUES (16829,'fencing_degen',3,0,0,0,0,1,1,224,22,0);
INSERT INTO `item_weapon` VALUES (16830,'gluttony_sword',3,0,0,0,0,2,1,295,44,0);
INSERT INTO `item_weapon` VALUES (16831,'greed_scimitar',3,0,0,0,0,2,1,260,38,0);
INSERT INTO `item_weapon` VALUES (16832,'harpoon',8,0,0,0,0,1,1,396,8,0);
INSERT INTO `item_weapon` VALUES (16833,'bronze_spear',8,0,0,0,0,1,1,396,16,0);
INSERT INTO `item_weapon` VALUES (16834,'brass_spear',8,0,0,0,0,1,1,396,25,0);
INSERT INTO `item_weapon` VALUES (16835,'spear',8,0,0,0,0,1,1,396,34,0);
INSERT INTO `item_weapon` VALUES (16836,'halberd',8,0,0,0,0,1,1,396,42,0);
INSERT INTO `item_weapon` VALUES (16837,'trident',8,0,0,0,0,1,1,396,51,0);
INSERT INTO `item_weapon` VALUES (16838,'tonbo-giri',8,0,0,0,0,1,1,396,72,0);
INSERT INTO `item_weapon` VALUES (16839,'partisan',8,0,0,0,0,1,1,416,64,0);
INSERT INTO `item_weapon` VALUES (16840,'ox_tongue',8,0,0,0,0,1,1,396,70,0);
INSERT INTO `item_weapon` VALUES (16841,'wyvern_spear',8,0,0,0,0,1,1,396,68,0);
INSERT INTO `item_weapon` VALUES (16842,'golden_spear',8,0,0,0,0,1,1,396,66,0);
INSERT INTO `item_weapon` VALUES (16843,'draconis_lance',8,0,0,0,0,1,1,492,118,0);
INSERT INTO `item_weapon` VALUES (16844,'ryl.sqr._halberd',8,0,0,0,0,1,1,396,37,0);
INSERT INTO `item_weapon` VALUES (16845,'lance',8,0,0,0,0,1,1,492,51,0);
INSERT INTO `item_weapon` VALUES (16846,'bloody_lance',8,0,0,0,0,1,1,507,79,0);
INSERT INTO `item_weapon` VALUES (16847,'mythril_lance',8,0,0,0,0,1,1,492,69,0);
INSERT INTO `item_weapon` VALUES (16848,'darksteel_lance',8,0,0,0,0,1,1,507,78,0);
INSERT INTO `item_weapon` VALUES (16849,'cermet_lance',8,0,0,0,0,1,1,468,80,0);
INSERT INTO `item_weapon` VALUES (16850,'mercurial_spear',8,0,0,0,0,1,3,396,23,0);
INSERT INTO `item_weapon` VALUES (16851,'r.k._army_lance',8,0,0,0,0,1,1,396,56,0);
INSERT INTO `item_weapon` VALUES (16852,'ryl.spr._spear',8,0,0,0,0,1,1,396,28,0);
INSERT INTO `item_weapon` VALUES (16853,'lizard_piercer',8,0,0,0,0,1,1,365,36,0);
INSERT INTO `item_weapon` VALUES (16854,'vougiers_contus',8,0,0,0,0,1,1,492,122,0);
INSERT INTO `item_weapon` VALUES (16855,'colossal_lance',8,0,0,0,0,1,1,492,88,0);
INSERT INTO `item_weapon` VALUES (16856,'obelisk',8,0,0,0,0,1,1,396,13,0);
INSERT INTO `item_weapon` VALUES (16857,'wind_spear',8,0,0,0,0,1,1,385,56,0);
INSERT INTO `item_weapon` VALUES (16858,'sacred_lance',8,0,0,0,0,1,1,492,74,0);
INSERT INTO `item_weapon` VALUES (16859,'bronze_spear_+1',8,0,0,0,0,1,1,385,17,0);
INSERT INTO `item_weapon` VALUES (16860,'holy_lance',8,0,0,0,0,1,1,492,74,0);
INSERT INTO `item_weapon` VALUES (16861,'ice_lance',8,0,0,0,0,1,1,492,89,0);
INSERT INTO `item_weapon` VALUES (16862,'harpoon_+1',8,0,0,0,0,1,1,385,9,0);
INSERT INTO `item_weapon` VALUES (16863,'cruel_spear',8,0,0,0,0,1,1,385,29,0);
INSERT INTO `item_weapon` VALUES (16864,'brass_spear_+1',8,0,0,0,0,1,1,385,26,0);
INSERT INTO `item_weapon` VALUES (16865,'spear_+1',8,0,0,0,0,1,1,385,35,0);
INSERT INTO `item_weapon` VALUES (16866,'halberd_+1',8,0,0,0,0,1,1,385,43,0);
INSERT INTO `item_weapon` VALUES (16867,'orc_piercer',8,0,0,0,0,1,1,396,48,0);
INSERT INTO `item_weapon` VALUES (16868,'heavy_halberd',8,0,0,0,0,1,1,419,56,0);
INSERT INTO `item_weapon` VALUES (16869,'thundercloud',8,0,0,0,0,1,1,396,59,0);
INSERT INTO `item_weapon` VALUES (16870,'envy_spear',8,0,0,0,0,1,1,435,67,0);
INSERT INTO `item_weapon` VALUES (16871,'kamayari',8,0,0,0,0,1,1,396,58,0);
INSERT INTO `item_weapon` VALUES (16872,'kamayari_+1',8,0,0,0,0,1,1,385,59,0);
INSERT INTO `item_weapon` VALUES (16873,'wyvern_spear_+1',8,0,0,0,0,1,1,385,69,0);
INSERT INTO `item_weapon` VALUES (16874,'partisan_+1',8,0,0,0,0,1,1,403,65,0);
INSERT INTO `item_weapon` VALUES (16875,'golden_spear_+1',8,0,0,0,0,1,1,385,67,0);
INSERT INTO `item_weapon` VALUES (16876,'lance_+1',8,0,0,0,0,1,1,478,52,0);
INSERT INTO `item_weapon` VALUES (16877,'mythril_lance_+1',8,0,0,0,0,1,1,478,70,0);
INSERT INTO `item_weapon` VALUES (16878,'dst._lance_+1',8,0,0,0,0,1,1,492,79,0);
INSERT INTO `item_weapon` VALUES (16879,'cermet_lance_+1',8,0,0,0,0,1,1,453,81,0);
INSERT INTO `item_weapon` VALUES (16880,'holy_lance_+1',8,0,0,0,0,1,1,478,75,0);
INSERT INTO `item_weapon` VALUES (16881,'carnage_lance',8,0,0,0,0,1,1,492,80,0);
INSERT INTO `item_weapon` VALUES (16882,'calamar',8,0,0,0,0,1,1,396,62,0);
INSERT INTO `item_weapon` VALUES (16883,'monsoon_spear',8,0,0,0,0,1,1,396,59,0);
INSERT INTO `item_weapon` VALUES (16884,'narval',8,0,0,0,0,1,1,492,83,0);
INSERT INTO `item_weapon` VALUES (16885,'gae_bolg',8,0,0,0,0,1,1,551,92,0);
INSERT INTO `item_weapon` VALUES (16886,'gnd.kgt._lance',8,0,0,0,0,1,1,492,80,0);
INSERT INTO `item_weapon` VALUES (16887,'peregrine',8,0,0,0,0,1,1,492,61,0);
INSERT INTO `item_weapon` VALUES (16888,'battle_fork',8,0,0,0,0,1,1,396,61,0);
INSERT INTO `item_weapon` VALUES (16889,'battle_fork_+1',8,0,0,0,0,1,1,385,62,0);
INSERT INTO `item_weapon` VALUES (16890,'obelisk_lance',8,0,0,0,0,1,1,492,57,0);
INSERT INTO `item_weapon` VALUES (16891,'obelisk_lance_+1',8,0,0,0,0,1,1,478,58,0);
INSERT INTO `item_weapon` VALUES (16892,'spear_of_trials',8,0,0,0,0,1,1,396,68,300);
INSERT INTO `item_weapon` VALUES (16893,'rsv.cpt._lance',8,0,0,0,0,1,1,365,69,0);
INSERT INTO `item_weapon` VALUES (16894,'ox_tongue_+1',8,0,0,0,0,1,1,385,71,0);
INSERT INTO `item_weapon` VALUES (16895,'ice_lance_+1',8,0,0,0,0,1,1,478,90,0);
INSERT INTO `item_weapon` VALUES (16896,'kunai',9,0,0,0,0,2,1,190,4,0);
INSERT INTO `item_weapon` VALUES (16897,'kageboshi',9,0,0,0,0,2,1,190,24,0);
INSERT INTO `item_weapon` VALUES (16898,'cmb.cst._kusabi',9,0,0,0,0,2,1,190,26,0);
INSERT INTO `item_weapon` VALUES (16899,'hototogisu',9,0,0,0,0,2,1,185,24,0);
INSERT INTO `item_weapon` VALUES (16900,'wakizashi',9,0,0,0,0,2,1,227,8,0);
INSERT INTO `item_weapon` VALUES (16901,'kodachi',9,0,0,0,0,2,1,227,19,0);
INSERT INTO `item_weapon` VALUES (16902,'sakurafubuki',9,0,0,0,0,2,1,227,24,0);
INSERT INTO `item_weapon` VALUES (16903,'kabutowari',9,0,0,0,0,2,1,227,30,0);
INSERT INTO `item_weapon` VALUES (16904,'fudo',9,0,0,0,0,2,1,227,39,0);
INSERT INTO `item_weapon` VALUES (16905,'bokuto',9,0,0,0,0,2,1,232,23,0);
INSERT INTO `item_weapon` VALUES (16906,'mokuto',9,0,0,0,0,2,1,232,11,0);
INSERT INTO `item_weapon` VALUES (16907,'busuto',9,0,0,0,0,2,1,232,16,0);
INSERT INTO `item_weapon` VALUES (16908,'yoto',9,0,0,0,0,2,1,232,25,0);
INSERT INTO `item_weapon` VALUES (16909,'kororito',9,0,0,0,0,2,1,232,33,0);
INSERT INTO `item_weapon` VALUES (16910,'mamushito',9,0,0,0,0,2,1,232,37,0);
INSERT INTO `item_weapon` VALUES (16911,'amanojaku',9,0,0,0,0,2,1,221,29,0);
INSERT INTO `item_weapon` VALUES (16912,'kitsutsuki',9,0,0,0,0,2,1,185,26,0);
INSERT INTO `item_weapon` VALUES (16913,'shinogi',9,0,0,0,0,2,1,227,28,0);
INSERT INTO `item_weapon` VALUES (16914,'kunai_+1',9,0,0,0,0,2,1,185,5,0);
INSERT INTO `item_weapon` VALUES (16915,'hien',9,0,0,0,0,2,1,190,21,0);
INSERT INTO `item_weapon` VALUES (16916,'hien_+1',9,0,0,0,0,2,1,185,22,0);
INSERT INTO `item_weapon` VALUES (16917,'suzume',9,0,0,0,0,2,1,190,11,0);
INSERT INTO `item_weapon` VALUES (16918,'wakizashi_+1',9,0,0,0,0,2,1,222,9,0);
INSERT INTO `item_weapon` VALUES (16919,'shinobi-gatana',9,0,0,0,0,2,1,227,11,0);
INSERT INTO `item_weapon` VALUES (16920,'shinobi-gatana_+1',9,0,0,0,0,2,1,222,12,0);
INSERT INTO `item_weapon` VALUES (16921,'kodachi_+1',9,0,0,0,0,2,1,222,20,0);
INSERT INTO `item_weapon` VALUES (16922,'sakurafubuki_+1',9,0,0,0,0,2,1,222,25,0);
INSERT INTO `item_weapon` VALUES (16923,'kabutowari_+1',9,0,0,0,0,2,1,222,31,0);
INSERT INTO `item_weapon` VALUES (16924,'hocho',9,0,0,0,0,2,1,227,30,0);
INSERT INTO `item_weapon` VALUES (16925,'mokuto_+1',9,0,0,0,0,2,1,227,12,0);
INSERT INTO `item_weapon` VALUES (16926,'bokuto_+1',9,0,0,0,0,2,1,227,24,0);
INSERT INTO `item_weapon` VALUES (16927,'busuto_+1',9,0,0,0,0,2,1,227,17,0);
INSERT INTO `item_weapon` VALUES (16928,'hellfire_sword',4,0,0,0,0,2,1,443,41,0);
INSERT INTO `item_weapon` VALUES (16929,'burning_claymore',4,0,0,0,0,2,1,431,27,0);
INSERT INTO `item_weapon` VALUES (16930,'mrc._greatsword',4,0,0,0,0,2,1,431,33,0);
INSERT INTO `item_weapon` VALUES (16931,'2-hand._sword_+1',4,0,0,0,0,2,1,443,36,0);
INSERT INTO `item_weapon` VALUES (16932,'greatsword_+1',4,0,0,0,0,2,1,443,56,0);
INSERT INTO `item_weapon` VALUES (16933,'dst._claymore_+1',4,0,0,0,0,2,1,475,72,0);
INSERT INTO `item_weapon` VALUES (16934,'braveheart',4,0,0,0,0,2,1,444,30,0);
INSERT INTO `item_weapon` VALUES (16935,'barbarians_sword',4,0,0,0,0,2,1,444,37,0);
INSERT INTO `item_weapon` VALUES (16936,'demonic_sword',4,0,0,0,0,2,1,456,44,0);
INSERT INTO `item_weapon` VALUES (16937,'icicle_sword',4,0,0,0,0,2,1,456,53,0);
INSERT INTO `item_weapon` VALUES (16938,'glorious_sword',4,0,0,0,0,2,1,456,68,0);
INSERT INTO `item_weapon` VALUES (16939,'ram-dao_+1',4,0,0,0,0,2,1,466,79,0);
INSERT INTO `item_weapon` VALUES (16940,'gerwitzs_sword',4,0,0,0,0,2,1,888,30,0);
INSERT INTO `item_weapon` VALUES (16941,'flamberge_+1',4,0,0,0,0,2,1,466,81,0);
INSERT INTO `item_weapon` VALUES (16942,'balmung',4,0,0,0,0,2,1,480,80,0);
INSERT INTO `item_weapon` VALUES (16943,'ascalon',4,0,0,0,0,2,1,458,76,0);
INSERT INTO `item_weapon` VALUES (16944,'lockheart',4,0,0,0,0,2,1,444,72,0);
INSERT INTO `item_weapon` VALUES (16945,'arondight',4,0,0,0,0,2,1,480,79,0);
INSERT INTO `item_weapon` VALUES (16946,'windurstian_sword',4,0,0,0,0,2,1,418,34,0);
INSERT INTO `item_weapon` VALUES (16947,'federation_sword',4,0,0,0,0,2,1,405,35,0);
INSERT INTO `item_weapon` VALUES (16948,'ryl.swd._blade_+1',4,0,0,0,0,2,1,466,57,0);
INSERT INTO `item_weapon` VALUES (16949,'ryl.swd._blade_+2',4,0,0,0,0,2,1,453,58,0);
INSERT INTO `item_weapon` VALUES (16950,'mythril_heart',4,0,0,0,0,2,1,480,80,0);
INSERT INTO `item_weapon` VALUES (16951,'mythril_heart_+1',4,0,0,0,0,2,1,466,81,0);
INSERT INTO `item_weapon` VALUES (16952,'sword_of_trials',4,0,0,0,0,2,1,444,74,300);
INSERT INTO `item_weapon` VALUES (16953,'rsv.cpt.grt._sword',4,0,0,0,0,2,1,444,75,0);
INSERT INTO `item_weapon` VALUES (16954,'pealing_nagan',4,0,0,0,0,2,1,480,84,0);
INSERT INTO `item_weapon` VALUES (16955,'nagan_+1',4,0,0,0,0,2,1,466,85,0);
INSERT INTO `item_weapon` VALUES (16956,'skofnung',4,0,0,0,0,2,1,444,78,0);
INSERT INTO `item_weapon` VALUES (16957,'faussar',4,0,0,0,0,2,1,480,61,0);
INSERT INTO `item_weapon` VALUES (16958,'faussar_+1',4,0,0,0,0,2,1,466,62,0);
INSERT INTO `item_weapon` VALUES (16959,'platoon_sword',4,0,0,0,0,2,1,444,33,0);
INSERT INTO `item_weapon` VALUES (16960,'uchigatana',10,0,0,0,0,2,1,420,24,0);
INSERT INTO `item_weapon` VALUES (16961,'murasame',10,0,0,0,0,2,1,420,72,0);
INSERT INTO `item_weapon` VALUES (16962,'ashura',10,0,0,0,0,2,1,420,45,0);
INSERT INTO `item_weapon` VALUES (16963,'taimakuniyuki',10,0,0,0,0,2,1,420,89,0);
INSERT INTO `item_weapon` VALUES (16964,'zanbato',10,0,0,0,0,2,1,464,73,0);
INSERT INTO `item_weapon` VALUES (16965,'koryukagemitsu',10,0,0,0,0,2,1,450,67,0);
INSERT INTO `item_weapon` VALUES (16966,'tachi',10,0,0,0,0,2,1,450,21,0);
INSERT INTO `item_weapon` VALUES (16967,'mikazuki',10,0,0,0,0,2,1,450,58,0);
INSERT INTO `item_weapon` VALUES (16968,'kamewari',10,0,0,0,0,2,1,450,79,0);
INSERT INTO `item_weapon` VALUES (16969,'onikiri',10,0,0,0,0,2,1,450,74,0);
INSERT INTO `item_weapon` VALUES (16970,'hosodachi',10,0,0,0,0,2,1,428,51,0);
INSERT INTO `item_weapon` VALUES (16971,'yukitsugu',10,0,0,0,0,2,1,450,84,0);
INSERT INTO `item_weapon` VALUES (16972,'kazaridachi',10,0,0,0,0,2,1,450,76,0);
INSERT INTO `item_weapon` VALUES (16973,'homura',10,0,0,0,0,2,1,463,47,0);
INSERT INTO `item_weapon` VALUES (16974,'dotanuki',10,0,0,0,0,2,1,420,65,0);
INSERT INTO `item_weapon` VALUES (16975,'kanesada',10,0,0,0,0,2,1,420,36,0);
INSERT INTO `item_weapon` VALUES (16976,'onimaru',10,0,0,0,0,2,1,450,77,0);
INSERT INTO `item_weapon` VALUES (16977,'yukitsugu_+1',10,0,0,0,0,2,1,437,85,0);
INSERT INTO `item_weapon` VALUES (16978,'uchigatana_+1',10,0,0,0,0,2,1,407,25,0);
INSERT INTO `item_weapon` VALUES (16979,'ashura_+1',10,0,0,0,0,2,1,407,46,0);
INSERT INTO `item_weapon` VALUES (16980,'sukesada',10,0,0,0,0,2,1,399,69,0);
INSERT INTO `item_weapon` VALUES (16981,'tachi_+1',10,0,0,0,0,2,1,437,22,0);
INSERT INTO `item_weapon` VALUES (16982,'nodachi',10,0,0,0,0,2,1,450,30,0);
INSERT INTO `item_weapon` VALUES (16983,'nodachi_+1',10,0,0,0,0,2,1,437,31,0);
INSERT INTO `item_weapon` VALUES (16984,'jindachi',10,0,0,0,0,2,1,450,69,0);
INSERT INTO `item_weapon` VALUES (16985,'jindachi_+1',10,0,0,0,0,2,1,437,70,0);
INSERT INTO `item_weapon` VALUES (16986,'homura_+1',10,0,0,0,0,2,1,450,48,0);
INSERT INTO `item_weapon` VALUES (16987,'okanehira',10,0,0,0,0,2,1,450,38,0);
INSERT INTO `item_weapon` VALUES (16988,'kotetsu',10,0,0,0,0,2,1,450,40,0);
INSERT INTO `item_weapon` VALUES (16989,'mikazuki_+1',10,0,0,0,0,2,1,437,59,0);
INSERT INTO `item_weapon` VALUES (16990,'daihannya',10,0,0,0,0,2,1,450,72,0);
INSERT INTO `item_weapon` VALUES (16991,'odenta',10,0,0,0,0,2,1,450,63,0);
INSERT INTO `item_weapon` VALUES (16992,'slice_of_bluetail',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (16993,'peeled_crayfish',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (16994,'slice_of_carp',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (16995,'rotten_meat',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (16996,'sardine_ball',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (16997,'crayfish_ball',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (16998,'insect_ball',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (16999,'trout_ball',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17000,'meatball',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17001,'giant_shell_bug',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17002,'robber_rig',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17003,'super_scoop',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17004,'judge_minnow',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17005,'lufaise_fly',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17006,'drill_calamary',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17007,'dwarf_pugil',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17008,'reg._mmm_ball',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17009,'large_mmm_ball',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17010,'goliath_worm',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17011,'ebisu_fishing_rod',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17012,'judges_rod',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17013,'goldfish_basket',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17014,'hume_fishing_rod',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17015,'halcyon_rod',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17016,'pet_food_alpha',0,0,0,0,0,0,1,84,50,0);
INSERT INTO `item_weapon` VALUES (17017,'pet_food_beta',0,0,0,0,0,0,1,84,150,0);
INSERT INTO `item_weapon` VALUES (17018,'pet_fd._gamma',0,0,0,0,0,0,1,84,300,0);
INSERT INTO `item_weapon` VALUES (17019,'pet_food_delta',0,0,0,0,0,0,1,85,500,0);
INSERT INTO `item_weapon` VALUES (17020,'pet_fd._epsilon',0,0,0,0,0,0,1,85,700,0);
INSERT INTO `item_weapon` VALUES (17021,'pet_food_zeta',0,0,0,0,0,0,1,85,900,0);
INSERT INTO `item_weapon` VALUES (17022,'pet_food_eta',0,0,0,0,0,0,1,85,1200,0);
INSERT INTO `item_weapon` VALUES (17023,'pet_food_theta',0,0,0,0,0,0,1,85,1600,0);
INSERT INTO `item_weapon` VALUES (17024,'ash_club',11,0,0,0,0,3,1,264,4,0);
INSERT INTO `item_weapon` VALUES (17025,'chestnut_club',11,0,0,0,0,3,1,264,9,0);
INSERT INTO `item_weapon` VALUES (17026,'bone_cudgel',11,0,0,0,0,3,1,264,12,0);
INSERT INTO `item_weapon` VALUES (17027,'oak_cudgel',11,0,0,0,0,3,1,264,15,0);
INSERT INTO `item_weapon` VALUES (17028,'freeswords_club',11,0,0,0,0,3,1,264,7,0);
INSERT INTO `item_weapon` VALUES (17029,'bouncer_club',11,0,0,0,0,3,1,264,10,0);
INSERT INTO `item_weapon` VALUES (17030,'great_club',11,0,0,0,0,3,1,267,19,0);
INSERT INTO `item_weapon` VALUES (17031,'shell_scepter',11,0,0,0,0,3,1,288,1,0);
INSERT INTO `item_weapon` VALUES (17032,'gobbie_gavel',11,0,0,0,0,3,1,288,1,0);
INSERT INTO `item_weapon` VALUES (17033,'bone_cudgel_+1',11,0,0,0,0,3,1,257,13,0);
INSERT INTO `item_weapon` VALUES (17034,'bronze_mace',11,0,0,0,0,3,1,300,6,0);
INSERT INTO `item_weapon` VALUES (17035,'mace',11,0,0,0,0,3,1,300,14,0);
INSERT INTO `item_weapon` VALUES (17036,'mythril_mace',11,0,0,0,0,3,1,300,20,0);
INSERT INTO `item_weapon` VALUES (17037,'darksteel_mace',11,0,0,0,0,3,1,315,32,0);
INSERT INTO `item_weapon` VALUES (17038,'buzdygan',11,0,0,0,0,3,1,300,34,0);
INSERT INTO `item_weapon` VALUES (17039,'platinum_mace',11,0,0,0,0,3,1,300,34,0);
INSERT INTO `item_weapon` VALUES (17040,'warp_cudgel',11,0,0,0,0,3,1,264,15,0);
INSERT INTO `item_weapon` VALUES (17041,'holy_mace',11,0,0,0,0,3,1,300,24,0);
INSERT INTO `item_weapon` VALUES (17042,'bronze_hammer',11,0,0,0,0,3,1,324,8,0);
INSERT INTO `item_weapon` VALUES (17043,'brass_hammer',11,0,0,0,0,3,1,324,13,0);
INSERT INTO `item_weapon` VALUES (17044,'warhammer',11,0,0,0,0,3,1,324,17,0);
INSERT INTO `item_weapon` VALUES (17045,'maul',11,0,0,0,0,3,1,324,22,0);
INSERT INTO `item_weapon` VALUES (17046,'darksteel_maul',11,0,0,0,0,3,1,340,39,0);
INSERT INTO `item_weapon` VALUES (17047,'magnus_hammer',11,0,0,0,0,3,1,310,49,0);
INSERT INTO `item_weapon` VALUES (17048,'decurions_hammer',11,0,0,0,0,3,1,324,16,0);
INSERT INTO `item_weapon` VALUES (17049,'maple_wand',11,0,0,0,0,3,1,216,3,0);
INSERT INTO `item_weapon` VALUES (17050,'willow_wand',11,0,0,0,0,3,1,216,5,0);
INSERT INTO `item_weapon` VALUES (17051,'yew_wand',11,0,0,0,0,3,1,216,7,0);
INSERT INTO `item_weapon` VALUES (17052,'chestnut_wand',11,0,0,0,0,3,1,216,10,0);
INSERT INTO `item_weapon` VALUES (17053,'rose_wand',11,0,0,0,0,3,1,216,14,0);
INSERT INTO `item_weapon` VALUES (17054,'ebony_wand',11,0,0,0,0,3,1,216,17,0);
INSERT INTO `item_weapon` VALUES (17056,'mythic_wand',11,0,0,0,0,3,1,216,17,0);
INSERT INTO `item_weapon` VALUES (17057,'tefnut_wand',11,0,0,0,0,3,1,216,42,0);
INSERT INTO `item_weapon` VALUES (17058,'caduceus',11,0,0,0,0,3,1,216,3,0);
INSERT INTO `item_weapon` VALUES (17059,'bronze_rod',11,0,0,0,0,3,1,288,5,0);
INSERT INTO `item_weapon` VALUES (17060,'rod',11,0,0,0,0,3,1,288,11,0);
INSERT INTO `item_weapon` VALUES (17061,'mythril_rod',11,0,0,0,0,3,1,288,14,0);
INSERT INTO `item_weapon` VALUES (17062,'bone_rod',11,0,0,0,0,3,1,288,17,0);
INSERT INTO `item_weapon` VALUES (17063,'darksteel_rod',11,0,0,0,0,3,1,302,22,0);
INSERT INTO `item_weapon` VALUES (17064,'scepter',11,0,0,0,0,3,1,288,26,0);
INSERT INTO `item_weapon` VALUES (17065,'platinum_rod',11,0,0,0,0,3,1,288,23,0);
INSERT INTO `item_weapon` VALUES (17066,'molva_maul',11,0,0,0,0,3,1,308,65,0);
INSERT INTO `item_weapon` VALUES (17067,'ryl._guards_rod',11,0,0,0,0,3,1,288,21,0);
INSERT INTO `item_weapon` VALUES (17068,'onion_rod',11,0,0,0,0,3,1,288,3,0);
INSERT INTO `item_weapon` VALUES (17069,'moepapa_mace',11,0,0,0,0,3,1,300,71,0);
INSERT INTO `item_weapon` VALUES (17070,'living_rod',11,0,0,0,0,3,1,288,24,0);
INSERT INTO `item_weapon` VALUES (17071,'heat_rod',11,0,0,0,0,3,1,288,12,0);
INSERT INTO `item_weapon` VALUES (17072,'liliths_rod',11,0,0,0,0,3,1,288,19,0);
INSERT INTO `item_weapon` VALUES (17073,'mistilteinn',11,0,0,0,0,3,1,216,22,0);
INSERT INTO `item_weapon` VALUES (17074,'chocobo_wand',11,0,0,0,0,3,1,216,3,0);
INSERT INTO `item_weapon` VALUES (17075,'star_rod',11,0,0,0,0,3,1,288,25,0);
INSERT INTO `item_weapon` VALUES (17076,'earth_wand',11,0,0,0,0,3,1,216,8,0);
INSERT INTO `item_weapon` VALUES (17077,'beneficus',11,0,0,0,0,3,1,288,38,0);
INSERT INTO `item_weapon` VALUES (17078,'siriti',11,0,0,0,0,3,1,216,46,0);
INSERT INTO `item_weapon` VALUES (17079,'winged_wand',11,0,0,0,0,3,1,216,46,0);
INSERT INTO `item_weapon` VALUES (17080,'holy_maul',11,0,0,0,0,3,1,324,26,0);
INSERT INTO `item_weapon` VALUES (17081,'brass_rod',11,0,0,0,0,3,1,288,8,0);
INSERT INTO `item_weapon` VALUES (17082,'tct.mag._wand',11,0,0,0,0,3,1,210,15,0);
INSERT INTO `item_weapon` VALUES (17083,'time_hammer',11,0,0,0,0,3,1,324,31,0);
INSERT INTO `item_weapon` VALUES (17085,'holy_wand',11,0,0,0,0,3,1,216,18,0);
INSERT INTO `item_weapon` VALUES (17086,'bronze_mace_+1',11,0,0,0,0,3,1,292,7,0);
INSERT INTO `item_weapon` VALUES (17087,'maple_wand_+1',11,0,0,0,0,3,1,210,4,0);
INSERT INTO `item_weapon` VALUES (17088,'ash_staff',12,0,0,0,0,3,1,366,5,0);
INSERT INTO `item_weapon` VALUES (17089,'holly_staff',12,0,0,0,0,3,1,366,10,0);
INSERT INTO `item_weapon` VALUES (17090,'elm_staff',12,0,0,0,0,3,1,366,15,0);
INSERT INTO `item_weapon` VALUES (17091,'oak_staff',12,0,0,0,0,3,1,366,21,0);
INSERT INTO `item_weapon` VALUES (17092,'mahogany_staff',12,0,0,0,0,3,1,366,30,0);
INSERT INTO `item_weapon` VALUES (17093,'rune_staff',12,0,0,0,0,3,1,366,32,0);
INSERT INTO `item_weapon` VALUES (17094,'wis.wiz._staff',12,0,0,0,0,3,1,366,28,0);
INSERT INTO `item_weapon` VALUES (17095,'ash_pole',12,0,0,0,0,3,1,402,11,0);
INSERT INTO `item_weapon` VALUES (17096,'holly_pole',12,0,0,0,0,3,1,402,20,0);
INSERT INTO `item_weapon` VALUES (17097,'elm_pole',12,0,0,0,0,3,1,402,29,0);
INSERT INTO `item_weapon` VALUES (17098,'oak_pole',12,0,0,0,0,3,1,402,37,0);
INSERT INTO `item_weapon` VALUES (17099,'mahogany_pole',12,0,0,0,0,3,1,402,51,0);
INSERT INTO `item_weapon` VALUES (17100,'ebony_pole',12,0,0,0,0,3,1,402,53,0);
INSERT INTO `item_weapon` VALUES (17101,'mythic_pole',12,0,0,0,0,3,1,402,55,0);
INSERT INTO `item_weapon` VALUES (17102,'eight-sided_pole',12,0,0,0,0,3,1,402,57,0);
INSERT INTO `item_weapon` VALUES (17103,'mercenarys_pole',12,0,0,0,0,3,1,402,22,0);
INSERT INTO `item_weapon` VALUES (17104,'onion_staff',12,0,0,0,0,3,1,366,4,0);
INSERT INTO `item_weapon` VALUES (17105,'soulscourge',12,0,0,0,0,3,1,366,60,0);
INSERT INTO `item_weapon` VALUES (17106,'rockmasher',12,0,0,0,0,3,1,402,48,0);
INSERT INTO `item_weapon` VALUES (17108,'healing_staff',12,0,0,0,0,3,1,366,29,0);
INSERT INTO `item_weapon` VALUES (17110,'celeritas_pole',12,0,0,0,0,3,1,390,75,0);
INSERT INTO `item_weapon` VALUES (17111,'bronze_rod_+1',11,0,0,0,0,3,1,280,6,0);
INSERT INTO `item_weapon` VALUES (17112,'fulcrum_pole',12,0,0,0,0,3,1,412,92,0);
INSERT INTO `item_weapon` VALUES (17113,'owleyes',11,0,0,0,0,3,1,217,22,0);
INSERT INTO `item_weapon` VALUES (17114,'holy_maul_+1',11,0,0,0,0,3,1,315,27,0);
INSERT INTO `item_weapon` VALUES (17115,'warhammer_+1',11,0,0,0,0,3,1,315,18,0);
INSERT INTO `item_weapon` VALUES (17116,'misery_staff',12,0,0,0,0,3,1,366,14,0);
INSERT INTO `item_weapon` VALUES (17117,'hypno_staff',12,0,0,0,0,3,1,366,17,0);
INSERT INTO `item_weapon` VALUES (17118,'lituus_+1',12,0,0,0,0,3,1,390,61,0);
INSERT INTO `item_weapon` VALUES (17119,'elm_pole_+1',12,0,0,0,0,3,1,390,30,0);
INSERT INTO `item_weapon` VALUES (17120,'oak_pole_+1',12,0,0,0,0,3,1,390,38,0);
INSERT INTO `item_weapon` VALUES (17121,'maul_+1',11,0,0,0,0,3,1,315,23,0);
INSERT INTO `item_weapon` VALUES (17122,'ash_pole_+1',12,0,0,0,0,3,1,390,12,0);
INSERT INTO `item_weapon` VALUES (17123,'ash_staff_+1',12,0,0,0,0,3,1,356,6,0);
INSERT INTO `item_weapon` VALUES (17124,'holly_pole_+1',12,0,0,0,0,3,1,390,21,0);
INSERT INTO `item_weapon` VALUES (17125,'holly_staff_+1',12,0,0,0,0,3,1,356,11,0);
INSERT INTO `item_weapon` VALUES (17126,'elm_staff_+1',12,0,0,0,0,3,1,356,16,0);
INSERT INTO `item_weapon` VALUES (17127,'oak_staff_+1',12,0,0,0,0,3,1,356,22,0);
INSERT INTO `item_weapon` VALUES (17128,'lgn._staff',12,0,0,0,0,3,1,376,12,0);
INSERT INTO `item_weapon` VALUES (17129,'musketeers_pole',12,0,0,0,0,3,1,390,45,0);
INSERT INTO `item_weapon` VALUES (17130,'freeswords_staff',12,0,0,0,0,3,1,346,9,0);
INSERT INTO `item_weapon` VALUES (17131,'lituus',12,0,0,0,0,3,1,402,60,0);
INSERT INTO `item_weapon` VALUES (17132,'monster_signa',12,0,0,0,0,3,1,366,12,0);
INSERT INTO `item_weapon` VALUES (17133,'chanters_staff',12,0,0,0,0,3,1,366,20,0);
INSERT INTO `item_weapon` VALUES (17134,'dolphin_staff',12,0,0,0,0,3,1,366,16,0);
INSERT INTO `item_weapon` VALUES (17135,'walrus_staff',12,0,0,0,0,3,1,366,26,0);
INSERT INTO `item_weapon` VALUES (17136,'sloth_wand',11,0,0,0,0,3,1,237,17,0);
INSERT INTO `item_weapon` VALUES (17137,'ash_club_+1',11,0,0,0,0,3,1,257,5,0);
INSERT INTO `item_weapon` VALUES (17138,'willow_wand_+1',11,0,0,0,0,3,1,210,6,0);
INSERT INTO `item_weapon` VALUES (17139,'solid_club',11,0,0,0,0,3,1,257,10,0);
INSERT INTO `item_weapon` VALUES (17140,'yew_wand_+1',11,0,0,0,0,3,1,210,8,0);
INSERT INTO `item_weapon` VALUES (17141,'solid_wand',11,0,0,0,0,3,1,210,11,0);
INSERT INTO `item_weapon` VALUES (17142,'oak_cudgel_+1',11,0,0,0,0,3,1,257,16,0);
INSERT INTO `item_weapon` VALUES (17143,'rose_wand_+1',11,0,0,0,0,3,1,210,15,0);
INSERT INTO `item_weapon` VALUES (17144,'bronze_hammer_+1',11,0,0,0,0,3,1,315,9,0);
INSERT INTO `item_weapon` VALUES (17145,'mace_+1',11,0,0,0,0,3,1,291,15,0);
INSERT INTO `item_weapon` VALUES (17146,'rod_+1',11,0,0,0,0,3,1,280,12,0);
INSERT INTO `item_weapon` VALUES (17147,'mythril_mace_+1',11,0,0,0,0,3,1,291,21,0);
INSERT INTO `item_weapon` VALUES (17148,'brass_rod_+1',11,0,0,0,0,3,1,280,9,0);
INSERT INTO `item_weapon` VALUES (17149,'brass_hammer_+1',11,0,0,0,0,3,1,315,14,0);
INSERT INTO `item_weapon` VALUES (17150,'ryl.sqr._mace',11,0,0,0,0,3,1,291,18,0);
INSERT INTO `item_weapon` VALUES (17151,'msk.cmd._rod',11,0,0,0,0,3,1,280,22,0);
INSERT INTO `item_weapon` VALUES (17152,'shortbow',25,0,0,0,0,1,1,360,5,0);
INSERT INTO `item_weapon` VALUES (17153,'self_bow',25,4,0,0,0,1,1,450,14,0);
INSERT INTO `item_weapon` VALUES (17154,'wrapped_bow',25,0,0,0,0,1,1,360,19,0);
INSERT INTO `item_weapon` VALUES (17155,'composite_bow',25,4,0,0,0,1,1,450,36,0);
INSERT INTO `item_weapon` VALUES (17156,'kaman',25,0,0,0,0,1,1,360,32,0);
INSERT INTO `item_weapon` VALUES (17157,'rapid_bow',25,0,0,0,0,1,1,360,37,0);
INSERT INTO `item_weapon` VALUES (17158,'rune_bow',25,0,0,0,0,1,1,360,38,0);
INSERT INTO `item_weapon` VALUES (17159,'freeswords_bow',25,0,0,0,0,1,1,360,12,0);
INSERT INTO `item_weapon` VALUES (17160,'longbow',25,4,0,0,0,1,1,540,17,0);
INSERT INTO `item_weapon` VALUES (17161,'power_bow',25,4,0,0,0,1,1,540,30,0);
INSERT INTO `item_weapon` VALUES (17162,'great_bow',25,4,0,0,0,1,1,540,43,0);
INSERT INTO `item_weapon` VALUES (17163,'battle_bow',25,4,0,0,0,1,1,540,54,0);
INSERT INTO `item_weapon` VALUES (17164,'war_bow',25,4,0,0,0,1,1,540,65,0);
INSERT INTO `item_weapon` VALUES (17165,'arco_de_velocidad',25,0,0,0,0,1,1,300,28,0);
INSERT INTO `item_weapon` VALUES (17166,'lamian_kaman',25,0,0,0,0,1,1,270,19,0);
INSERT INTO `item_weapon` VALUES (17167,'ryl.arc._longbow',25,4,0,0,0,1,1,540,24,0);
INSERT INTO `item_weapon` VALUES (17170,'speed_bow',25,0,0,0,0,1,1,324,25,0);
INSERT INTO `item_weapon` VALUES (17172,'wrapped_bow_+1',25,0,0,0,0,1,1,351,20,0);
INSERT INTO `item_weapon` VALUES (17173,'war_bow_+1',25,4,0,0,0,1,1,524,66,0);
INSERT INTO `item_weapon` VALUES (17174,'judges_bow',25,4,0,0,0,1,1,540,100,0);
INSERT INTO `item_weapon` VALUES (17175,'shortbow_+1',25,0,0,0,0,1,1,351,6,0);
INSERT INTO `item_weapon` VALUES (17176,'self_bow_+1',25,4,0,0,0,1,1,441,15,0);
INSERT INTO `item_weapon` VALUES (17177,'longbow_+1',25,4,0,0,0,1,1,524,18,0);
INSERT INTO `item_weapon` VALUES (17178,'power_bow_+1',25,4,0,0,0,1,1,524,31,0);
INSERT INTO `item_weapon` VALUES (17179,'composite_bow_+1',25,4,0,0,0,1,1,441,37,0);
INSERT INTO `item_weapon` VALUES (17180,'great_bow_+1',25,4,0,0,0,1,1,524,44,0);
INSERT INTO `item_weapon` VALUES (17181,'battle_bow_+1',25,4,0,0,0,1,1,524,55,0);
INSERT INTO `item_weapon` VALUES (17182,'kaman_+1',25,0,0,0,0,1,1,350,33,0);
INSERT INTO `item_weapon` VALUES (17183,'hunters_longbow',25,4,0,0,0,1,1,490,27,0);
INSERT INTO `item_weapon` VALUES (17184,'assassins_bow',25,0,0,0,0,1,1,330,21,0);
INSERT INTO `item_weapon` VALUES (17185,'siege_bow',25,4,0,0,0,1,1,540,83,0);
INSERT INTO `item_weapon` VALUES (17186,'sagittarius_bow',25,0,0,0,0,1,1,330,34,0);
INSERT INTO `item_weapon` VALUES (17187,'eurytos_bow',25,4,0,0,0,1,1,490,71,0);
INSERT INTO `item_weapon` VALUES (17188,'sniping_bow',25,4,0,0,0,1,1,360,27,0);
INSERT INTO `item_weapon` VALUES (17189,'rapid_bow_+1',25,0,0,0,0,1,1,350,38,0);
INSERT INTO `item_weapon` VALUES (17190,'sarnga',25,4,0,0,0,1,1,720,72,0);
INSERT INTO `item_weapon` VALUES (17191,'pharaohs_bow',25,0,0,0,0,1,1,360,36,0);
INSERT INTO `item_weapon` VALUES (17192,'ifrits_bow',25,0,0,0,0,1,1,360,40,0);
INSERT INTO `item_weapon` VALUES (17193,'shadow_bow',25,0,0,0,0,1,1,330,24,0);
INSERT INTO `item_weapon` VALUES (17194,'shadow_bow_+1',25,0,0,0,0,1,1,320,25,0);
INSERT INTO `item_weapon` VALUES (17195,'windurstian_bow',25,0,0,0,0,1,1,350,13,0);
INSERT INTO `item_weapon` VALUES (17196,'federation_bow',25,0,0,0,0,1,1,340,14,0);
INSERT INTO `item_weapon` VALUES (17197,'san_dorian_bow',25,4,0,0,0,1,1,524,25,0);
INSERT INTO `item_weapon` VALUES (17198,'kingdom_bow',25,4,0,0,0,1,1,508,26,0);
INSERT INTO `item_weapon` VALUES (17199,'loxley_bow',25,4,0,0,0,1,1,120,12,0);
INSERT INTO `item_weapon` VALUES (17200,'rosenbogen',25,0,0,0,0,1,1,360,38,0);
INSERT INTO `item_weapon` VALUES (17201,'rosenbogen_+1',25,0,0,0,0,1,1,350,39,0);
INSERT INTO `item_weapon` VALUES (17202,'platoon_bow',25,0,0,0,0,1,1,360,15,0);
INSERT INTO `item_weapon` VALUES (17203,'shikar_bow',25,4,0,0,0,1,1,540,54,0);
INSERT INTO `item_weapon` VALUES (17204,'mighty_bow',25,4,0,0,0,1,1,450,53,0);
INSERT INTO `item_weapon` VALUES (17205,'gendawa',25,4,0,0,0,1,1,600,76,0);
INSERT INTO `item_weapon` VALUES (17206,'gendawa_+1',25,4,0,0,0,1,1,582,77,0);
INSERT INTO `item_weapon` VALUES (17207,'expunger',25,0,0,0,0,1,1,360,26,500);
INSERT INTO `item_weapon` VALUES (17208,'hamayumi',25,4,0,0,0,1,1,524,43,0);
INSERT INTO `item_weapon` VALUES (17209,'martial_bow',25,4,0,0,0,1,1,540,67,0);
INSERT INTO `item_weapon` VALUES (17210,'martial_gun',26,1,0,0,0,1,1,612,39,0);
INSERT INTO `item_weapon` VALUES (17211,'almogavar_bow',26,0,0,0,0,1,1,288,15,0);
INSERT INTO `item_weapon` VALUES (17212,'selenes_bow',25,4,0,0,0,1,1,540,72,0);
INSERT INTO `item_weapon` VALUES (17213,'staurobow',26,0,0,0,0,1,1,288,36,0);
INSERT INTO `item_weapon` VALUES (17214,'staurobow_+1',26,0,0,0,0,1,1,280,37,0);
INSERT INTO `item_weapon` VALUES (17215,'thugs_zamburak',26,0,0,0,0,1,1,288,24,0);
INSERT INTO `item_weapon` VALUES (17216,'light_crossbow',26,0,0,0,0,1,1,288,6,0);
INSERT INTO `item_weapon` VALUES (17217,'crossbow',26,0,0,0,0,1,1,288,12,0);
INSERT INTO `item_weapon` VALUES (17218,'zamburak',26,0,0,0,0,1,1,288,19,0);
INSERT INTO `item_weapon` VALUES (17219,'arbalest',26,0,0,0,0,1,1,288,29,0);
INSERT INTO `item_weapon` VALUES (17220,'heavy_crossbow',26,0,0,0,0,1,1,288,34,0);
INSERT INTO `item_weapon` VALUES (17221,'rpt._crossbow',26,0,0,0,0,1,1,144,17,0);
INSERT INTO `item_weapon` VALUES (17222,'hexagun',26,1,0,0,0,1,1,480,30,0);
INSERT INTO `item_weapon` VALUES (17223,'lgn._crossbow',26,0,0,0,0,1,1,288,10,0);
INSERT INTO `item_weapon` VALUES (17224,'killer_crossbow',26,0,0,0,0,1,1,288,24,0);
INSERT INTO `item_weapon` VALUES (17225,'crossbow_+1',26,0,0,0,0,1,1,280,13,0);
INSERT INTO `item_weapon` VALUES (17226,'arbalest_+1',26,0,0,0,0,1,1,280,30,0);
INSERT INTO `item_weapon` VALUES (17227,'heavy_crossbow+1',26,0,0,0,0,1,1,280,35,0);
INSERT INTO `item_weapon` VALUES (17228,'light_crossbow_+1',26,0,0,0,0,1,1,280,7,0);
INSERT INTO `item_weapon` VALUES (17229,'zamburak_+1',26,0,0,0,0,1,1,280,20,0);
INSERT INTO `item_weapon` VALUES (17230,'power_crossbow',26,0,0,0,0,1,1,288,17,0);
INSERT INTO `item_weapon` VALUES (17231,'tells_crossbow',26,0,0,0,0,1,1,260,23,0);
INSERT INTO `item_weapon` VALUES (17232,'lion_crossbow',26,0,0,0,0,1,1,260,27,0);
INSERT INTO `item_weapon` VALUES (17233,'machine_crossbow',26,0,0,0,0,1,1,130,18,0);
INSERT INTO `item_weapon` VALUES (17234,'flagel._crossbow',26,0,0,0,0,1,1,288,34,0);
INSERT INTO `item_weapon` VALUES (17235,'armbrust',26,0,0,0,0,1,1,288,34,0);
INSERT INTO `item_weapon` VALUES (17236,'leo_crossbow',26,0,0,0,0,1,1,232,27,0);
INSERT INTO `item_weapon` VALUES (17237,'leo_crossbow_+1',26,0,0,0,0,1,1,204,27,0);
INSERT INTO `item_weapon` VALUES (17238,'bas._crossbow',26,0,0,0,0,1,1,280,11,0);
INSERT INTO `item_weapon` VALUES (17239,'rep._crossbow',26,0,0,0,0,1,1,272,12,0);
INSERT INTO `item_weapon` VALUES (17240,'lightning_bow',25,0,0,0,0,1,1,360,35,0);
INSERT INTO `item_weapon` VALUES (17241,'lightning_bow_+1',25,0,0,0,0,1,1,352,36,0);
INSERT INTO `item_weapon` VALUES (17242,'velocity_bow',26,0,0,0,0,1,1,216,26,0);
INSERT INTO `item_weapon` VALUES (17243,'velocity_bow_+1',26,0,0,0,0,1,1,210,27,0);
INSERT INTO `item_weapon` VALUES (17244,'othinus_bow',26,0,0,0,0,1,1,432,54,0);
INSERT INTO `item_weapon` VALUES (17245,'grosveneurs_bow',26,0,0,0,0,1,1,320,40,0);
INSERT INTO `item_weapon` VALUES (17246,'ziskas_crossbow',26,0,0,0,0,1,1,216,28,0);
INSERT INTO `item_weapon` VALUES (17247,'rikonodo',26,0,0,0,0,1,1,288,24,0);
INSERT INTO `item_weapon` VALUES (17248,'arquebus',26,1,0,0,0,1,1,600,18,0);
INSERT INTO `item_weapon` VALUES (17249,'magoichis_gun',26,1,0,0,0,1,1,600,38,0);
INSERT INTO `item_weapon` VALUES (17250,'matchlock_gun',26,1,0,0,0,1,1,600,36,0);
INSERT INTO `item_weapon` VALUES (17251,'hellfire',26,1,0,0,0,1,1,660,41,0);
INSERT INTO `item_weapon` VALUES (17252,'culverin',26,2,0,0,0,1,1,760,50,0);
INSERT INTO `item_weapon` VALUES (17253,'musketeer_gun',26,1,0,0,0,1,1,582,34,0);
INSERT INTO `item_weapon` VALUES (17254,'arquebus_+1',26,1,0,0,0,1,1,582,19,0);
INSERT INTO `item_weapon` VALUES (17255,'hakenbuechse',26,1,0,0,0,1,1,600,9,0);
INSERT INTO `item_weapon` VALUES (17256,'serpentine_gun',26,1,0,0,0,1,1,660,25,0);
INSERT INTO `item_weapon` VALUES (17257,'bandits_gun',26,1,0,0,0,1,1,600,14,0);
INSERT INTO `item_weapon` VALUES (17258,'bandits_gun_+1',26,1,0,0,0,1,1,582,15,0);
INSERT INTO `item_weapon` VALUES (17259,'pirates_gun',26,1,0,0,0,1,1,600,20,0);
INSERT INTO `item_weapon` VALUES (17260,'pirates_gun_+1',26,1,0,0,0,1,1,582,21,0);
INSERT INTO `item_weapon` VALUES (17261,'matchlock_gun_+1',26,1,0,0,0,1,1,582,37,0);
INSERT INTO `item_weapon` VALUES (17262,'corsairs_gun',26,1,0,0,0,1,1,600,41,0);
INSERT INTO `item_weapon` VALUES (17263,'corsairs_gun_+1',26,1,0,0,0,1,1,582,42,0);
INSERT INTO `item_weapon` VALUES (17264,'hellfire_+1',26,1,0,0,0,1,1,640,42,0);
INSERT INTO `item_weapon` VALUES (17265,'tanegashima',26,1,0,0,0,1,1,600,15,0);
INSERT INTO `item_weapon` VALUES (17266,'tanegashima_+1',26,1,0,0,0,1,1,582,16,0);
INSERT INTO `item_weapon` VALUES (17267,'negoroshiki',26,1,0,0,0,1,1,600,28,0);
INSERT INTO `item_weapon` VALUES (17268,'negoroshiki_+1',26,1,0,0,0,1,1,582,29,0);
INSERT INTO `item_weapon` VALUES (17269,'musketeer_gun_+1',26,1,0,0,0,1,1,565,35,0);
INSERT INTO `item_weapon` VALUES (17270,'musketeer_gun_+2',26,1,0,0,0,1,1,548,36,0);
INSERT INTO `item_weapon` VALUES (17271,'platoon_gun',26,1,0,0,0,1,1,600,15,0);
INSERT INTO `item_weapon` VALUES (17272,'military_gun',26,1,0,0,0,1,1,548,23,0);
INSERT INTO `item_weapon` VALUES (17273,'phineus_gun',26,1,0,0,0,1,1,600,49,0);
INSERT INTO `item_weapon` VALUES (17274,'deluxe_carbine',26,1,0,0,0,1,1,600,32,0);
INSERT INTO `item_weapon` VALUES (17275,'coffinmaker',26,1,0,0,0,1,1,600,27,500);
INSERT INTO `item_weapon` VALUES (17276,'atq._bullet_+1',26,1,0,0,0,1,1,249,61,0);
INSERT INTO `item_weapon` VALUES (17277,'hedgehog_bomb',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (17278,'gold_bullet',26,1,0,0,0,1,1,247,46,0);
INSERT INTO `item_weapon` VALUES (17279,'moonring_blade_+1',27,0,0,0,0,1,1,294,28,0);
INSERT INTO `item_weapon` VALUES (17280,'boomerang',27,0,0,0,0,1,1,294,11,0);
INSERT INTO `item_weapon` VALUES (17281,'wingedge',27,0,0,0,0,1,1,294,15,0);
INSERT INTO `item_weapon` VALUES (17282,'cmb.cst._bmerang',27,0,0,0,0,1,1,294,21,0);
INSERT INTO `item_weapon` VALUES (17283,'jr.msk._chakram',27,0,0,0,0,1,1,302,23,0);
INSERT INTO `item_weapon` VALUES (17284,'chakram',27,0,0,0,0,1,1,294,16,0);
INSERT INTO `item_weapon` VALUES (17285,'moonring_blade',27,0,0,0,0,1,1,294,27,0);
INSERT INTO `item_weapon` VALUES (17286,'rising_sun',27,0,0,0,0,1,1,294,30,0);
INSERT INTO `item_weapon` VALUES (17287,'boomerang_+1',27,0,0,0,0,1,1,286,12,0);
INSERT INTO `item_weapon` VALUES (17288,'wingedge_+1',27,0,0,0,0,1,1,286,16,0);
INSERT INTO `item_weapon` VALUES (17289,'chakram_+1',27,0,0,0,0,1,1,286,17,0);
INSERT INTO `item_weapon` VALUES (17290,'coarse_boomerang',27,0,0,0,0,1,1,323,6,0);
INSERT INTO `item_weapon` VALUES (17291,'flame_boomerang',27,0,0,0,0,1,1,294,13,0);
INSERT INTO `item_weapon` VALUES (17292,'long_boomerang',27,0,0,0,0,1,1,294,18,0);
INSERT INTO `item_weapon` VALUES (17293,'yagudo_freezer',27,0,0,0,0,1,1,294,24,0);
INSERT INTO `item_weapon` VALUES (17294,'comet_tail',27,0,0,0,0,1,1,265,26,0);
INSERT INTO `item_weapon` VALUES (17295,'rising_sun_+1',27,0,0,0,0,1,1,286,31,0);
INSERT INTO `item_weapon` VALUES (17296,'pebble',27,0,0,0,0,1,1,276,5,0);
INSERT INTO `item_weapon` VALUES (17297,'throwing_coin',27,0,0,0,0,1,1,276,16,0);
INSERT INTO `item_weapon` VALUES (17298,'tathlum',27,0,0,0,0,1,1,276,24,0);
INSERT INTO `item_weapon` VALUES (17299,'astragalos',27,0,0,0,0,1,1,276,32,0);
INSERT INTO `item_weapon` VALUES (17300,'platinum_bullet',26,1,0,0,0,1,1,249,46,0);
INSERT INTO `item_weapon` VALUES (17301,'shuriken',27,3,0,0,0,1,1,192,29,0);
INSERT INTO `item_weapon` VALUES (17302,'juji_shuriken',27,3,0,0,0,1,1,192,41,0);
INSERT INTO `item_weapon` VALUES (17303,'manji_shuriken',27,3,0,0,0,1,1,192,63,0);
INSERT INTO `item_weapon` VALUES (17304,'fuma_shuriken',27,3,0,0,0,1,1,192,72,0);
INSERT INTO `item_weapon` VALUES (17305,'cluster_arm',27,0,0,0,0,1,1,300,7,0);
INSERT INTO `item_weapon` VALUES (17306,'snoll_arm',27,0,0,0,0,1,1,300,7,0);
INSERT INTO `item_weapon` VALUES (17307,'dart',27,0,0,0,0,1,1,168,6,0);
INSERT INTO `item_weapon` VALUES (17308,'hawkeye',27,0,0,0,0,1,1,168,9,0);
INSERT INTO `item_weapon` VALUES (17309,'pinwheel',27,0,0,0,0,1,1,168,12,0);
INSERT INTO `item_weapon` VALUES (17310,'hyo',27,0,0,0,0,1,1,168,15,0);
INSERT INTO `item_weapon` VALUES (17311,'dart_+1',27,0,0,0,0,1,1,168,21,0);
INSERT INTO `item_weapon` VALUES (17312,'iron_bullet',26,1,0,0,0,1,1,240,55,0);
INSERT INTO `item_weapon` VALUES (17313,'grenade',27,0,0,0,0,1,1,300,13,0);
INSERT INTO `item_weapon` VALUES (17314,'quake_grenade',27,0,0,0,0,1,1,300,18,0);
INSERT INTO `item_weapon` VALUES (17315,'riot_grenade',27,0,0,0,0,1,1,300,21,0);
INSERT INTO `item_weapon` VALUES (17316,'bomb_arm',27,0,0,0,0,1,1,300,6,0);
INSERT INTO `item_weapon` VALUES (17317,'gold_arrow',25,0,0,0,0,1,1,93,17,0);
INSERT INTO `item_weapon` VALUES (17318,'wooden_arrow',25,0,0,0,0,1,1,120,5,0);
INSERT INTO `item_weapon` VALUES (17319,'bone_arrow',25,0,0,0,0,1,1,120,9,0);
INSERT INTO `item_weapon` VALUES (17320,'iron_arrow',25,0,0,0,0,1,1,120,14,0);
INSERT INTO `item_weapon` VALUES (17321,'silver_arrow',25,0,0,0,0,1,1,120,19,0);
INSERT INTO `item_weapon` VALUES (17322,'fire_arrow',25,0,0,0,0,1,1,120,29,0);
INSERT INTO `item_weapon` VALUES (17323,'ice_arrow',25,0,0,0,0,1,1,120,29,0);
INSERT INTO `item_weapon` VALUES (17324,'lightning_arrow',25,0,0,0,0,1,1,120,29,0);
INSERT INTO `item_weapon` VALUES (17325,'kabura_arrow',25,0,0,0,0,1,1,90,38,0);
INSERT INTO `item_weapon` VALUES (17326,'judges_arrow',25,0,0,0,0,1,1,120,100,0);
INSERT INTO `item_weapon` VALUES (17327,'gnd.kgt._arrow',25,0,0,0,0,1,1,50,10,0);
INSERT INTO `item_weapon` VALUES (17328,'gld.msk._bolt',26,0,0,0,0,1,1,140,60,0);
INSERT INTO `item_weapon` VALUES (17329,'ptr.prt._arrow',25,0,0,0,0,1,1,120,40,0);
INSERT INTO `item_weapon` VALUES (17330,'stone_arrow',25,0,0,0,0,1,1,120,5,0);
INSERT INTO `item_weapon` VALUES (17331,'old_arrow',25,0,0,0,0,1,1,126,4,0);
INSERT INTO `item_weapon` VALUES (17332,'fang_arrow',25,0,0,0,0,1,1,90,15,0);
INSERT INTO `item_weapon` VALUES (17333,'rune_arrow',25,0,0,0,0,1,1,120,32,0);
INSERT INTO `item_weapon` VALUES (17334,'platinum_arrow',25,0,0,0,0,1,1,93,20,0);
INSERT INTO `item_weapon` VALUES (17335,'rusty_bolt',26,0,0,0,0,1,1,200,9,0);
INSERT INTO `item_weapon` VALUES (17336,'crossbow_bolt',26,0,0,0,0,1,1,192,10,0);
INSERT INTO `item_weapon` VALUES (17337,'mythril_bolt',26,0,0,0,0,1,1,192,40,0);
INSERT INTO `item_weapon` VALUES (17338,'darksteel_bolt',26,0,0,0,0,1,1,192,50,0);
INSERT INTO `item_weapon` VALUES (17339,'bronze_bolt',26,0,0,0,0,1,1,192,10,0);
INSERT INTO `item_weapon` VALUES (17340,'bullet',26,1,0,0,0,1,1,240,46,0);
INSERT INTO `item_weapon` VALUES (17341,'silver_bullet',26,1,0,0,0,1,1,240,81,0);
INSERT INTO `item_weapon` VALUES (17342,'cannon_shell',26,2,0,0,0,1,1,300,90,0);
INSERT INTO `item_weapon` VALUES (17343,'bronze_bullet',26,1,0,0,0,1,1,240,3,0);
INSERT INTO `item_weapon` VALUES (17344,'cornette',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17345,'flute',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17346,'siren_flute',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17347,'piccolo',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17348,'traversiere',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17349,'faerie_piccolo',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17350,'angels_flute',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17351,'gemshorn',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17352,'horn',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17353,'maple_harp',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17354,'harp',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17355,'rose_harp',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17356,'lamia_harp',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17357,'ebony_harp',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17358,'oneiros_harp',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17359,'mythic_harp',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17360,'langeleik',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17361,'crumhorn',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17362,'shofar',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17363,'mass_chalemie',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17364,'cythara_anglica',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17365,'frenzy_fife',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17366,'marys_horn',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17367,'ryl.spr._horn',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17368,'piccolo_+1',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17369,'cornette_+1',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17370,'gemshorn_+1',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17371,'horn_+1',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17372,'flute_+1',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17373,'maple_harp_+1',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17374,'harp_+1',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17375,'traversiere_+1',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17376,'rose_harp_+1',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17377,'crumhorn_+1',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17378,'angels_flute_+1',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17379,'hamelin_flute',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17380,'mithran_fish._rod',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17381,'comp._fishing_rod',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17382,'s.h._fishing_rod',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17383,'clothespole',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17384,'carbon_fish._rod',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17385,'glass_fiber_f._rod',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17386,'lu_shangs_f._rod',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17387,'tarutaru_f._rod',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17388,'fastwater_f._rod',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17389,'bamboo_fish._rod',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17390,'yew_fishing_rod',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17391,'willow_fish._rod',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17392,'sliced_sardine',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17393,'sliced_cod',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17394,'peeled_lobster',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17395,'lugworm',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17396,'little_worm',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17397,'shell_bug',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17398,'rogue_rig',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17399,'sabiki_rig',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17400,'sinking_minnow',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17401,'lizard_lure',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17402,'shrimp_lure',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17403,'frog_lure',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17404,'worm_lure',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17405,'fly_lure',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17406,'judges_lure',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17407,'minnow',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17408,'great_club_+1',11,0,0,0,0,3,1,259,20,0);
INSERT INTO `item_weapon` VALUES (17409,'mythril_rod_+1',11,0,0,0,0,3,1,280,15,0);
INSERT INTO `item_weapon` VALUES (17410,'bone_rod_+1',11,0,0,0,0,3,1,280,18,0);
INSERT INTO `item_weapon` VALUES (17411,'holy_mace_+1',11,0,0,0,0,3,1,291,25,0);
INSERT INTO `item_weapon` VALUES (17412,'wild_cudgel',11,0,0,0,0,3,1,264,7,0);
INSERT INTO `item_weapon` VALUES (17413,'hermits_wand',11,0,0,0,0,3,1,216,6,0);
INSERT INTO `item_weapon` VALUES (17414,'pixie_mace',11,0,0,0,0,3,1,300,16,0);
INSERT INTO `item_weapon` VALUES (17415,'shellbuster',11,0,0,0,0,3,1,264,18,0);
INSERT INTO `item_weapon` VALUES (17416,'arcana_breaker',11,0,0,0,0,3,1,324,34,0);
INSERT INTO `item_weapon` VALUES (17417,'rabbit_stick',11,0,0,0,0,3,1,264,5,0);
INSERT INTO `item_weapon` VALUES (17418,'moonlight_wand',11,0,0,0,0,3,1,264,8,0);
INSERT INTO `item_weapon` VALUES (17419,'artemiss_wand',11,0,0,0,0,3,1,264,11,0);
INSERT INTO `item_weapon` VALUES (17420,'selenes_wand',11,0,0,0,0,3,1,264,14,0);
INSERT INTO `item_weapon` VALUES (17421,'moonwatch_wand',11,0,0,0,0,3,1,264,17,0);
INSERT INTO `item_weapon` VALUES (17422,'blessed_hammer',11,0,0,0,0,3,1,324,27,0);
INSERT INTO `item_weapon` VALUES (17423,'casting_wand',11,0,0,0,0,3,1,216,12,0);
INSERT INTO `item_weapon` VALUES (17424,'spiked_club',12,0,0,0,0,3,1,402,26,0);
INSERT INTO `item_weapon` VALUES (17425,'spiked_club_+1',12,0,0,0,0,3,1,390,27,0);
INSERT INTO `item_weapon` VALUES (17426,'replica_maul',11,0,0,0,0,3,1,324,5,0);
INSERT INTO `item_weapon` VALUES (17427,'ebony_wand_+1',11,0,0,0,0,3,1,210,18,0);
INSERT INTO `item_weapon` VALUES (17428,'darksteel_mace_+1',11,0,0,0,0,3,1,306,33,0);
INSERT INTO `item_weapon` VALUES (17429,'dominion_mace',11,0,0,0,0,3,1,300,29,0);
INSERT INTO `item_weapon` VALUES (17430,'fey_wand',11,0,0,0,0,3,1,216,15,0);
INSERT INTO `item_weapon` VALUES (17431,'platinum_mace_+1',11,0,0,0,0,3,1,291,35,0);
INSERT INTO `item_weapon` VALUES (17432,'darksteel_maul_+1',11,0,0,0,0,3,1,334,40,0);
INSERT INTO `item_weapon` VALUES (17433,'mythic_wand_+1',11,0,0,0,0,3,1,210,18,0);
INSERT INTO `item_weapon` VALUES (17434,'holy_wand_+1',11,0,0,0,0,3,1,210,19,0);
INSERT INTO `item_weapon` VALUES (17435,'darksteel_rod_+1',11,0,0,0,0,3,1,297,23,0);
INSERT INTO `item_weapon` VALUES (17436,'platinum_rod_+1',11,0,0,0,0,3,1,280,24,0);
INSERT INTO `item_weapon` VALUES (17437,'curse_wand',11,0,0,0,0,3,1,288,22,0);
INSERT INTO `item_weapon` VALUES (17438,'titans_cudgel',11,0,0,0,0,3,1,278,22,0);
INSERT INTO `item_weapon` VALUES (17439,'leviathans_rod',11,0,0,0,0,3,1,288,22,0);
INSERT INTO `item_weapon` VALUES (17440,'kraken_club',11,0,0,0,0,3,8,264,11,0);
INSERT INTO `item_weapon` VALUES (17441,'eremites_wand',11,0,0,0,0,3,1,216,9,0);
INSERT INTO `item_weapon` VALUES (17442,'eremites_wand_+1',11,0,0,0,0,3,1,210,10,0);
INSERT INTO `item_weapon` VALUES (17443,'thoths_wand',11,0,0,0,0,3,1,264,21,0);
INSERT INTO `item_weapon` VALUES (17444,'windurstian_club',11,0,0,0,0,3,1,257,8,0);
INSERT INTO `item_weapon` VALUES (17445,'federation_club',11,0,0,0,0,3,1,250,9,0);
INSERT INTO `item_weapon` VALUES (17446,'t.m._wand_+1',11,0,0,0,0,3,1,203,16,0);
INSERT INTO `item_weapon` VALUES (17447,'t.m._wand_+2',11,0,0,0,0,3,1,197,17,0);
INSERT INTO `item_weapon` VALUES (17448,'san_dorian_mace',11,0,0,0,0,3,1,282,19,0);
INSERT INTO `item_weapon` VALUES (17449,'kingdom_mace',11,0,0,0,0,3,1,273,20,0);
INSERT INTO `item_weapon` VALUES (17450,'healing_mace',11,0,0,0,0,3,1,300,26,0);
INSERT INTO `item_weapon` VALUES (17451,'morgenstern',11,0,0,0,0,3,1,310,27,500);
INSERT INTO `item_weapon` VALUES (17452,'bastokan_hammer',11,0,0,0,0,3,1,315,17,0);
INSERT INTO `item_weapon` VALUES (17453,'republic_hammer',11,0,0,0,0,3,1,306,18,0);
INSERT INTO `item_weapon` VALUES (17454,'asklepios',11,0,0,0,0,3,1,288,21,0);
INSERT INTO `item_weapon` VALUES (17455,'skirnirs_wand',11,0,0,0,0,3,1,216,17,0);
INSERT INTO `item_weapon` VALUES (17456,'club_of_trials',11,0,0,0,0,3,1,267,29,300);
INSERT INTO `item_weapon` VALUES (17457,'snr.msk._rod',11,0,0,0,0,3,1,288,25,0);
INSERT INTO `item_weapon` VALUES (17458,'rsv.cpt._mace',11,0,0,0,0,3,1,288,25,0);
INSERT INTO `item_weapon` VALUES (17459,'scepter_+1',11,0,0,0,0,3,1,280,27,0);
INSERT INTO `item_weapon` VALUES (17460,'buzdygan_+1',11,0,0,0,0,3,1,291,35,0);
INSERT INTO `item_weapon` VALUES (17461,'rune_rod',11,0,0,0,0,3,1,288,26,0);
INSERT INTO `item_weapon` VALUES (17462,'platoon_mace',11,0,0,0,0,3,1,300,14,0);
INSERT INTO `item_weapon` VALUES (17463,'sealed_mace',11,0,0,0,0,3,1,300,21,0);
INSERT INTO `item_weapon` VALUES (17464,'purgatory_mace',11,0,0,0,0,3,1,324,41,0);
INSERT INTO `item_weapon` VALUES (17465,'mighty_cudgel',11,0,0,0,0,3,1,288,30,0);
INSERT INTO `item_weapon` VALUES (17466,'dia_wand',11,0,0,0,0,3,1,216,11,0);
INSERT INTO `item_weapon` VALUES (17467,'martial_wand',11,0,0,0,0,3,1,290,35,0);
INSERT INTO `item_weapon` VALUES (17468,'raise_rod',11,0,0,0,0,3,1,288,10,0);
INSERT INTO `item_weapon` VALUES (17469,'raise_ii_rod',11,0,0,0,0,3,1,288,20,0);
INSERT INTO `item_weapon` VALUES (17470,'pealing_buzdygan',11,0,0,0,0,3,1,300,34,0);
INSERT INTO `item_weapon` VALUES (17471,'horrent_mace',11,0,0,0,0,3,1,340,40,0);
INSERT INTO `item_weapon` VALUES (17472,'cross-counters',1,0,0,0,0,4,1,576,19,0);
INSERT INTO `item_weapon` VALUES (17473,'torama_cesti',1,0,0,0,0,4,1,520,6,0);
INSERT INTO `item_weapon` VALUES (17474,'grapnel',0,0,0,0,0,0,1,300,3,0);
INSERT INTO `item_weapon` VALUES (17475,'dst._katars_+1',1,0,0,0,0,4,1,555,14,0);
INSERT INTO `item_weapon` VALUES (17476,'cat_baghnakhs_+1',1,0,0,0,0,4,1,531,3,0);
INSERT INTO `item_weapon` VALUES (17477,'bone_patas_+1',1,0,0,0,0,4,1,566,17,0);
INSERT INTO `item_weapon` VALUES (17478,'beat_cesti',1,0,0,0,0,4,1,528,4,0);
INSERT INTO `item_weapon` VALUES (17479,'behem._cesti_+1',1,0,0,0,0,4,1,520,8,0);
INSERT INTO `item_weapon` VALUES (17480,'dmd._knuckles_+1',1,0,0,0,0,4,1,566,18,0);
INSERT INTO `item_weapon` VALUES (17481,'kaiser_knuckles',1,0,0,0,0,4,1,566,20,0);
INSERT INTO `item_weapon` VALUES (17482,'jamadhars_+1',1,0,0,0,0,4,1,555,15,0);
INSERT INTO `item_weapon` VALUES (17483,'venom_katars_+1',1,0,0,0,0,4,1,555,15,0);
INSERT INTO `item_weapon` VALUES (17484,'stun_jamadhars_+1',1,0,0,0,0,4,1,555,16,0);
INSERT INTO `item_weapon` VALUES (17485,'dragon_claws_+1',1,0,0,0,0,4,1,541,14,0);
INSERT INTO `item_weapon` VALUES (17486,'stun_claws_+1',1,0,0,0,0,4,1,541,13,0);
INSERT INTO `item_weapon` VALUES (17487,'corrosive_claws',1,0,0,0,0,4,1,537,10,0);
INSERT INTO `item_weapon` VALUES (17488,'cermet_claws_+1',1,0,0,0,0,4,1,522,12,0);
INSERT INTO `item_weapon` VALUES (17489,'gold_patas_+1',1,0,0,0,0,4,1,586,19,0);
INSERT INTO `item_weapon` VALUES (17490,'feral_fangs',1,0,0,0,0,4,1,576,19,0);
INSERT INTO `item_weapon` VALUES (17491,'spartan_cesti',1,0,0,0,0,4,1,593,20,0);
INSERT INTO `item_weapon` VALUES (17492,'shivas_claws',1,0,0,0,0,4,1,540,11,0);
INSERT INTO `item_weapon` VALUES (17493,'tropical_punches',1,0,0,0,0,4,1,480,1,0);
INSERT INTO `item_weapon` VALUES (17494,'trp._punches_+1',1,0,0,0,0,4,1,480,2,0);
INSERT INTO `item_weapon` VALUES (17495,'san_dorian_cesti',1,0,0,0,0,4,1,518,3,0);
INSERT INTO `item_weapon` VALUES (17496,'kingdom_cesti',1,0,0,0,0,4,1,513,4,0);
INSERT INTO `item_weapon` VALUES (17497,'win._baghnakhs',1,0,0,0,0,4,1,537,4,0);
INSERT INTO `item_weapon` VALUES (17498,'fed._baghnakhs',1,0,0,0,0,4,1,528,5,0);
INSERT INTO `item_weapon` VALUES (17499,'bas._knuckles',1,0,0,0,0,4,1,566,5,0);
INSERT INTO `item_weapon` VALUES (17500,'republic_knuckles',1,0,0,0,0,4,1,556,6,0);
INSERT INTO `item_weapon` VALUES (17501,'t.m._hooks_+1',1,0,0,0,0,4,1,561,15,0);
INSERT INTO `item_weapon` VALUES (17502,'t.m._hooks_+2',1,0,0,0,0,4,1,551,16,0);
INSERT INTO `item_weapon` VALUES (17503,'exocets',1,0,0,0,0,4,1,531,10,0);
INSERT INTO `item_weapon` VALUES (17504,'pagures',1,0,0,0,0,4,1,586,14,0);
INSERT INTO `item_weapon` VALUES (17505,'narasimhas_cesti',1,0,0,0,0,4,1,480,6,0);
INSERT INTO `item_weapon` VALUES (17506,'vishnus_cesti',1,0,0,0,0,4,1,480,7,0);
INSERT INTO `item_weapon` VALUES (17507,'knuckles_of_trials',1,0,0,0,0,4,1,576,16,300);
INSERT INTO `item_weapon` VALUES (17508,'mst.cst.baghnakhs',1,0,0,0,0,4,1,546,15,0);
INSERT INTO `item_weapon` VALUES (17509,'destroyers',1,0,0,0,0,4,1,528,5,500);
INSERT INTO `item_weapon` VALUES (17510,'vampiric_claws',1,0,0,0,0,2,1,540,8,0);
INSERT INTO `item_weapon` VALUES (17511,'indra_katars',1,0,0,0,0,4,1,564,19,0);
INSERT INTO `item_weapon` VALUES (17512,'hydro_baghnakhs',1,0,0,0,0,4,1,540,4,0);
INSERT INTO `item_weapon` VALUES (17513,'hyd.baghnakhs_+1',1,0,0,0,0,4,1,535,5,0);
INSERT INTO `item_weapon` VALUES (17514,'hydro_claws',1,0,0,0,0,4,1,546,7,0);
INSERT INTO `item_weapon` VALUES (17515,'hydro_claws_+1',1,0,0,0,0,4,1,541,8,0);
INSERT INTO `item_weapon` VALUES (17516,'hydro_patas',1,0,0,0,0,4,1,576,16,0);
INSERT INTO `item_weapon` VALUES (17517,'hydro_patas_+1',1,0,0,0,0,4,1,566,17,0);
INSERT INTO `item_weapon` VALUES (17518,'manoples_+1',1,0,0,0,0,4,1,586,21,0);
INSERT INTO `item_weapon` VALUES (17519,'platoon_cesti',1,0,0,0,0,4,1,528,4,0);
INSERT INTO `item_weapon` VALUES (17520,'heavy_staff',12,0,0,0,0,3,1,356,31,0);
INSERT INTO `item_weapon` VALUES (17521,'mahogany_pole_+1',12,0,0,0,0,3,1,390,52,0);
INSERT INTO `item_weapon` VALUES (17522,'pride_staff',12,0,0,0,0,3,1,402,30,0);
INSERT INTO `item_weapon` VALUES (17523,'quarterstaff',12,0,0,0,0,3,1,402,40,0);
INSERT INTO `item_weapon` VALUES (17524,'footmans_staff',12,0,0,0,0,3,1,390,41,0);
INSERT INTO `item_weapon` VALUES (17525,'ebony_pole_+1',12,0,0,0,0,3,1,390,54,0);
INSERT INTO `item_weapon` VALUES (17526,'mythic_pole_+1',12,0,0,0,0,3,1,390,56,0);
INSERT INTO `item_weapon` VALUES (17527,'pole_of_trials',12,0,0,0,0,3,1,402,55,300);
INSERT INTO `item_weapon` VALUES (17528,'astral_signa',12,0,0,0,0,3,1,366,32,0);
INSERT INTO `item_weapon` VALUES (17529,'sunlight_pole',12,0,0,0,0,3,1,402,46,0);
INSERT INTO `item_weapon` VALUES (17530,'mst.cst._pole',12,0,0,0,0,3,1,366,34,0);
INSERT INTO `item_weapon` VALUES (17531,'ramuhs_staff',12,0,0,0,0,3,1,366,29,0);
INSERT INTO `item_weapon` VALUES (17532,'kukulcans_staff',12,0,0,0,0,3,1,366,22,0);
INSERT INTO `item_weapon` VALUES (17533,'whale_staff',12,0,0,0,0,3,1,366,18,0);
INSERT INTO `item_weapon` VALUES (17534,'whale_staff_+1',12,0,0,0,0,3,1,356,19,0);
INSERT INTO `item_weapon` VALUES (17535,'windurstian_pole',12,0,0,0,0,3,1,390,23,0);
INSERT INTO `item_weapon` VALUES (17536,'federation_pole',12,0,0,0,0,3,1,378,24,0);
INSERT INTO `item_weapon` VALUES (17537,'windurstian_staff',12,0,0,0,0,3,1,336,10,0);
INSERT INTO `item_weapon` VALUES (17538,'federation_staff',12,0,0,0,0,3,1,326,11,0);
INSERT INTO `item_weapon` VALUES (17539,'msk._pole_+1',12,0,0,0,0,3,1,378,46,0);
INSERT INTO `item_weapon` VALUES (17540,'msk._pole_+2',12,0,0,0,0,3,1,366,47,0);
INSERT INTO `item_weapon` VALUES (17541,'bastokan_staff',12,0,0,0,0,3,1,366,13,0);
INSERT INTO `item_weapon` VALUES (17542,'republic_staff',12,0,0,0,0,3,1,356,14,0);
INSERT INTO `item_weapon` VALUES (17543,'battle_staff',12,0,0,0,0,3,1,402,49,0);
INSERT INTO `item_weapon` VALUES (17544,'battle_staff_+1',12,0,0,0,0,3,1,390,50,0);
INSERT INTO `item_weapon` VALUES (17545,'fire_staff',12,0,0,0,0,3,1,366,30,0);
INSERT INTO `item_weapon` VALUES (17546,'vulcans_staff',12,0,0,0,0,3,1,356,35,0);
INSERT INTO `item_weapon` VALUES (17547,'ice_staff',12,0,0,0,0,3,1,366,30,0);
INSERT INTO `item_weapon` VALUES (17548,'aquilos_staff',12,0,0,0,0,3,1,356,35,0);
INSERT INTO `item_weapon` VALUES (17549,'wind_staff',12,0,0,0,0,3,1,366,30,0);
INSERT INTO `item_weapon` VALUES (17550,'austers_staff',12,0,0,0,0,3,1,356,35,0);
INSERT INTO `item_weapon` VALUES (17551,'earth_staff',12,0,0,0,0,3,1,366,30,0);
INSERT INTO `item_weapon` VALUES (17552,'terras_staff',12,0,0,0,0,3,1,356,35,0);
INSERT INTO `item_weapon` VALUES (17553,'thunder_staff',12,0,0,0,0,3,1,366,30,0);
INSERT INTO `item_weapon` VALUES (17554,'jupiters_staff',12,0,0,0,0,3,1,356,35,0);
INSERT INTO `item_weapon` VALUES (17555,'water_staff',12,0,0,0,0,3,1,366,30,0);
INSERT INTO `item_weapon` VALUES (17556,'neptunes_staff',12,0,0,0,0,3,1,356,35,0);
INSERT INTO `item_weapon` VALUES (17557,'light_staff',12,0,0,0,0,3,1,366,30,0);
INSERT INTO `item_weapon` VALUES (17558,'apollos_staff',12,0,0,0,0,3,1,356,35,0);
INSERT INTO `item_weapon` VALUES (17559,'dark_staff',12,0,0,0,0,3,1,366,30,0);
INSERT INTO `item_weapon` VALUES (17560,'plutos_staff',12,0,0,0,0,3,1,356,35,0);
INSERT INTO `item_weapon` VALUES (17561,'revenging_staff',12,0,0,0,0,3,1,366,28,0);
INSERT INTO `item_weapon` VALUES (17562,'rvg._staff_+1',12,0,0,0,0,3,1,356,29,0);
INSERT INTO `item_weapon` VALUES (17563,'power_staff',12,0,0,0,0,3,1,356,31,0);
INSERT INTO `item_weapon` VALUES (17564,'cocytus_pole',12,0,0,0,0,3,1,402,52,0);
INSERT INTO `item_weapon` VALUES (17565,'trick_staff',12,0,0,0,0,3,1,356,1,0);
INSERT INTO `item_weapon` VALUES (17566,'treat_staff',12,0,0,0,0,3,1,356,1,0);
INSERT INTO `item_weapon` VALUES (17567,'kirins_pole',12,0,0,0,0,3,1,402,60,0);
INSERT INTO `item_weapon` VALUES (17568,'eight-sd._pole_+1',12,0,0,0,0,3,1,390,58,0);
INSERT INTO `item_weapon` VALUES (17569,'iron-splitter',12,0,0,0,0,3,1,412,64,0);
INSERT INTO `item_weapon` VALUES (17570,'iron-splitter_+1',12,0,0,0,0,3,1,399,65,0);
INSERT INTO `item_weapon` VALUES (17571,'platoon_pole',12,0,0,0,0,3,1,366,13,0);
INSERT INTO `item_weapon` VALUES (17572,'dusky_staff',12,0,0,0,0,3,1,366,20,0);
INSERT INTO `item_weapon` VALUES (17573,'himmel_stock',12,0,0,0,0,3,1,366,19,0);
INSERT INTO `item_weapon` VALUES (17574,'archalauss_pole',12,0,0,0,0,3,1,402,48,0);
INSERT INTO `item_weapon` VALUES (17575,'somnus_signa',12,0,0,0,0,3,1,402,62,0);
INSERT INTO `item_weapon` VALUES (17576,'grim_staff',12,0,0,0,0,3,1,390,60,0);
INSERT INTO `item_weapon` VALUES (17577,'capricorn_staff',12,0,0,0,0,3,1,366,43,0);
INSERT INTO `item_weapon` VALUES (17578,'zen_pole',12,0,0,0,0,3,1,402,55,0);
INSERT INTO `item_weapon` VALUES (17579,'wyvern_perch',12,0,0,0,0,3,1,402,57,0);
INSERT INTO `item_weapon` VALUES (17580,'military_pole',12,0,0,0,0,3,1,378,29,0);
INSERT INTO `item_weapon` VALUES (17581,'mighty_pole',12,0,0,0,0,3,1,402,56,0);
INSERT INTO `item_weapon` VALUES (17582,'prelatic_pole',12,0,0,0,0,3,1,402,55,0);
INSERT INTO `item_weapon` VALUES (17583,'kgd._signet_staff',12,0,0,0,0,3,1,366,1,0);
INSERT INTO `item_weapon` VALUES (17584,'rep._signet_staff',12,0,0,0,0,3,1,366,1,0);
INSERT INTO `item_weapon` VALUES (17585,'fed._signet_staff',12,0,0,0,0,3,1,366,1,0);
INSERT INTO `item_weapon` VALUES (17586,'mercurial_pole',12,0,0,0,0,3,5,366,4,0);
INSERT INTO `item_weapon` VALUES (17587,'trick_staff_ii',12,0,0,0,0,3,1,356,2,0);
INSERT INTO `item_weapon` VALUES (17588,'treat_staff_ii',12,0,0,0,0,3,1,356,2,0);
INSERT INTO `item_weapon` VALUES (17589,'thyrsusstab',12,0,0,0,0,3,1,402,52,500);
INSERT INTO `item_weapon` VALUES (17590,'primate_staff',12,0,0,0,0,3,1,412,68,0);
INSERT INTO `item_weapon` VALUES (17591,'primate_staff_+1',12,0,0,0,0,3,1,399,69,0);
INSERT INTO `item_weapon` VALUES (17592,'kinkobo',12,0,0,0,0,3,1,412,68,0);
INSERT INTO `item_weapon` VALUES (17593,'martial_staff',12,0,0,0,0,3,1,390,56,0);
INSERT INTO `item_weapon` VALUES (17594,'gelong_staff',12,0,0,0,0,3,1,390,14,0);
INSERT INTO `item_weapon` VALUES (17595,'hope_staff',12,0,0,0,0,3,1,366,40,0);
INSERT INTO `item_weapon` VALUES (17596,'steel-splitter',12,0,0,0,0,3,1,412,64,0);
INSERT INTO `item_weapon` VALUES (17597,'dragon_staff',12,0,0,0,0,3,1,366,18,0);
INSERT INTO `item_weapon` VALUES (17598,'bahamuts_staff',12,0,0,0,0,3,1,366,55,0);
INSERT INTO `item_weapon` VALUES (17599,'diaboloss_pole',12,0,0,0,0,3,1,402,57,0);
INSERT INTO `item_weapon` VALUES (17600,'stun_knife_+1',2,0,0,0,0,1,1,195,22,0);
INSERT INTO `item_weapon` VALUES (17601,'demons_knife',2,0,0,0,0,1,1,211,22,0);
INSERT INTO `item_weapon` VALUES (17602,'demons_knife_+1',2,0,0,0,0,1,1,201,23,0);
INSERT INTO `item_weapon` VALUES (17603,'cermet_kukri_+1',2,0,0,0,0,1,1,188,23,0);
INSERT INTO `item_weapon` VALUES (17604,'venom_kukri_+1',2,0,0,0,0,1,1,200,25,0);
INSERT INTO `item_weapon` VALUES (17605,'acid_dagger',2,0,0,0,0,1,1,183,10,0);
INSERT INTO `item_weapon` VALUES (17606,'corrosive_dagger',2,0,0,0,0,1,1,178,11,0);
INSERT INTO `item_weapon` VALUES (17607,'corrosive_baselard',2,0,0,0,0,1,1,181,15,0);
INSERT INTO `item_weapon` VALUES (17608,'corrosive_knife',2,0,0,0,0,1,1,190,13,0);
INSERT INTO `item_weapon` VALUES (17609,'cermet_knife_+1',2,0,0,0,0,1,1,180,21,0);
INSERT INTO `item_weapon` VALUES (17610,'bone_knife',2,0,0,0,0,1,1,195,17,0);
INSERT INTO `item_weapon` VALUES (17611,'bone_knife_+1',2,0,0,0,0,1,1,190,18,0);
INSERT INTO `item_weapon` VALUES (17612,'beetle_knife',2,0,0,0,0,1,1,195,20,0);
INSERT INTO `item_weapon` VALUES (17613,'beetle_knife_+1',2,0,0,0,0,1,1,190,21,0);
INSERT INTO `item_weapon` VALUES (17614,'stun_kukri_+1',2,0,0,0,0,1,1,206,27,0);
INSERT INTO `item_weapon` VALUES (17615,'chicken_knife',2,0,0,0,0,1,1,176,21,0);
INSERT INTO `item_weapon` VALUES (17616,'dagger_of_trials',2,0,0,0,0,1,1,200,27,300);
INSERT INTO `item_weapon` VALUES (17617,'mst.cst._knife',2,0,0,0,0,1,1,176,24,0);
INSERT INTO `item_weapon` VALUES (17618,'kidney_dagger',2,0,0,0,0,1,1,183,18,0);
INSERT INTO `item_weapon` VALUES (17619,'daylight_dagger',2,0,0,0,0,1,1,183,28,0);
INSERT INTO `item_weapon` VALUES (17620,'misericorde_+1',2,0,0,0,0,1,1,178,28,0);
INSERT INTO `item_weapon` VALUES (17621,'gully_+1',2,0,0,0,0,1,1,200,30,0);
INSERT INTO `item_weapon` VALUES (17622,'buccaneers_knife',2,0,0,0,0,1,1,200,17,0);
INSERT INTO `item_weapon` VALUES (17623,'btm._knife',2,0,0,0,0,1,1,200,27,0);
INSERT INTO `item_weapon` VALUES (17624,'anubiss_knife',2,0,0,0,0,1,1,212,22,0);
INSERT INTO `item_weapon` VALUES (17625,'ponderous_gully',2,0,0,0,0,1,1,205,29,0);
INSERT INTO `item_weapon` VALUES (17626,'auric_dagger',2,0,0,0,0,1,1,201,39,0);
INSERT INTO `item_weapon` VALUES (17627,'garudas_dagger',2,0,0,0,0,1,1,183,19,0);
INSERT INTO `item_weapon` VALUES (17628,'behemoth_knife',2,0,0,0,0,1,1,211,31,0);
INSERT INTO `item_weapon` VALUES (17629,'behem._knife_+1',2,0,0,0,0,1,1,201,32,0);
INSERT INTO `item_weapon` VALUES (17630,'hawkers_knife',2,0,0,0,0,1,1,195,12,0);
INSERT INTO `item_weapon` VALUES (17631,'hawkers_knife_+1',2,0,0,0,0,1,1,190,13,0);
INSERT INTO `item_weapon` VALUES (17632,'colichemarde_+1',3,0,0,0,0,2,1,220,32,0);
INSERT INTO `item_weapon` VALUES (17633,'rapier_+1',3,0,0,0,0,1,1,218,34,0);
INSERT INTO `item_weapon` VALUES (17634,'wasp_fleuret',3,0,0,0,0,1,1,221,35,0);
INSERT INTO `item_weapon` VALUES (17635,'schwert_+1',3,0,0,0,0,2,1,215,33,0);
INSERT INTO `item_weapon` VALUES (17636,'jagdplaute_+1',3,0,0,0,0,2,1,225,35,0);
INSERT INTO `item_weapon` VALUES (17637,'wing_sword_+1',3,0,0,0,0,2,1,213,36,0);
INSERT INTO `item_weapon` VALUES (17638,'katzbalger_+1',3,0,0,0,0,2,1,227,35,0);
INSERT INTO `item_weapon` VALUES (17639,'cutlass_+1',3,0,0,0,0,2,1,230,38,0);
INSERT INTO `item_weapon` VALUES (17640,'ptm._cutlass_+1',3,0,0,0,0,2,1,230,38,0);
INSERT INTO `item_weapon` VALUES (17641,'gold_sword_+1',3,0,0,0,0,2,1,233,39,0);
INSERT INTO `item_weapon` VALUES (17642,'hanger_+1',3,0,0,0,0,2,1,218,35,0);
INSERT INTO `item_weapon` VALUES (17643,'honor_sword',3,0,0,0,0,2,1,240,28,0);
INSERT INTO `item_weapon` VALUES (17644,'judges_sword',3,0,0,0,0,2,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17645,'espadon_+1',3,0,0,0,0,2,1,257,44,0);
INSERT INTO `item_weapon` VALUES (17646,'carnage_sword',3,0,0,0,0,2,1,264,43,0);
INSERT INTO `item_weapon` VALUES (17647,'aramiss_rapier',3,0,0,0,0,1,1,202,30,0);
INSERT INTO `item_weapon` VALUES (17648,'dragvandil',3,0,0,0,0,2,1,264,40,0);
INSERT INTO `item_weapon` VALUES (17649,'nightmare_sword',3,0,0,0,0,2,1,231,36,0);
INSERT INTO `item_weapon` VALUES (17650,'nadrs',3,0,0,0,0,2,1,236,18,0);
INSERT INTO `item_weapon` VALUES (17651,'dainslaif',3,0,0,0,0,2,1,264,43,0);
INSERT INTO `item_weapon` VALUES (17652,'joyeuse',3,0,0,0,0,1,2,224,35,0);
INSERT INTO `item_weapon` VALUES (17653,'hrotti',3,0,0,0,0,2,1,277,48,0);
INSERT INTO `item_weapon` VALUES (17654,'sapara_of_trials',3,0,0,0,0,2,1,236,38,300);
INSERT INTO `item_weapon` VALUES (17655,'snr.msk._scimitar',3,0,0,0,0,2,1,218,39,0);
INSERT INTO `item_weapon` VALUES (17656,'verdun_+1',3,0,0,0,0,1,1,218,37,0);
INSERT INTO `item_weapon` VALUES (17657,'anelace_+1',3,0,0,0,0,2,1,227,40,0);
INSERT INTO `item_weapon` VALUES (17658,'tutelary',3,0,0,0,0,2,1,226,35,0);
INSERT INTO `item_weapon` VALUES (17659,'seiryus_sword',3,0,0,0,0,2,1,240,45,0);
INSERT INTO `item_weapon` VALUES (17660,'kilij',3,0,0,0,0,2,1,236,31,0);
INSERT INTO `item_weapon` VALUES (17661,'storm_scimitar',3,0,0,0,0,2,1,236,39,0);
INSERT INTO `item_weapon` VALUES (17662,'company_sword',3,0,0,0,0,2,1,264,46,0);
INSERT INTO `item_weapon` VALUES (17663,'kilij_+1',3,0,0,0,0,2,1,229,32,0);
INSERT INTO `item_weapon` VALUES (17664,'firmament',3,0,0,0,0,2,1,233,44,0);
INSERT INTO `item_weapon` VALUES (17665,'ifrits_blade',3,0,0,0,0,2,1,236,36,0);
INSERT INTO `item_weapon` VALUES (17666,'jr.msk._tuck_+1',3,0,0,0,0,2,1,220,22,0);
INSERT INTO `item_weapon` VALUES (17667,'jr.msk._tuck_+2',3,0,0,0,0,2,1,214,23,0);
INSERT INTO `item_weapon` VALUES (17668,'firmament_+1',3,0,0,0,0,2,1,227,45,0);
INSERT INTO `item_weapon` VALUES (17669,'sagasinger',3,0,0,0,0,1,1,218,56,0);
INSERT INTO `item_weapon` VALUES (17670,'t.k._sword_+1',3,0,0,0,0,2,1,233,33,0);
INSERT INTO `item_weapon` VALUES (17671,'t.k._sword_+2',3,0,0,0,0,2,1,225,34,0);
INSERT INTO `item_weapon` VALUES (17672,'bastokan_sword',3,0,0,0,0,2,1,219,20,0);
INSERT INTO `item_weapon` VALUES (17673,'republic_sword',3,0,0,0,0,2,1,213,21,0);
INSERT INTO `item_weapon` VALUES (17674,'cmb.cst.scmtr._+1',3,0,0,0,0,2,1,223,27,0);
INSERT INTO `item_weapon` VALUES (17675,'cmb.cst.scmtr._+2',3,0,0,0,0,2,1,217,28,0);
INSERT INTO `item_weapon` VALUES (17676,'t.m._espadon_+1',3,0,0,0,0,2,1,249,38,0);
INSERT INTO `item_weapon` VALUES (17677,'t.m._espadon_+2',3,0,0,0,0,2,1,241,39,0);
INSERT INTO `item_weapon` VALUES (17678,'san_dorian_sword',3,0,0,0,0,2,1,222,11,0);
INSERT INTO `item_weapon` VALUES (17679,'kingdom_sword',3,0,0,0,0,2,1,216,12,0);
INSERT INTO `item_weapon` VALUES (17680,'msk._sword_+1',3,0,0,0,0,1,1,217,27,0);
INSERT INTO `item_weapon` VALUES (17681,'msk._sword_+2',3,0,0,0,0,1,1,210,28,0);
INSERT INTO `item_weapon` VALUES (17682,'sacred_sword',3,0,0,0,0,2,1,225,22,0);
INSERT INTO `item_weapon` VALUES (17683,'sacred_degen',3,0,0,0,0,1,1,224,24,0);
INSERT INTO `item_weapon` VALUES (17684,'griffinclaw',3,0,0,0,0,2,1,240,41,0);
INSERT INTO `item_weapon` VALUES (17685,'lex_talionis',3,0,0,0,0,2,1,226,39,0);
INSERT INTO `item_weapon` VALUES (17686,'spark_bilbo',3,0,0,0,0,2,1,226,11,0);
INSERT INTO `item_weapon` VALUES (17687,'spark_bilbo_+1',3,0,0,0,0,2,1,220,12,0);
INSERT INTO `item_weapon` VALUES (17688,'spark_degen',3,0,0,0,0,1,1,224,20,0);
INSERT INTO `item_weapon` VALUES (17689,'spark_degen_+1',3,0,0,0,0,1,1,218,21,0);
INSERT INTO `item_weapon` VALUES (17690,'spark_rapier',3,0,0,0,0,1,1,224,33,0);
INSERT INTO `item_weapon` VALUES (17691,'spark_rapier_+1',3,0,0,0,0,1,1,218,34,0);
INSERT INTO `item_weapon` VALUES (17692,'platoon_spatha',3,0,0,0,0,2,1,231,15,0);
INSERT INTO `item_weapon` VALUES (17693,'grudge_sword',3,0,0,0,0,2,1,240,26,0);
INSERT INTO `item_weapon` VALUES (17694,'guespiere',3,0,0,0,0,2,1,226,38,0);
INSERT INTO `item_weapon` VALUES (17695,'bayards_sword',3,0,0,0,0,2,1,240,43,0);
INSERT INTO `item_weapon` VALUES (17696,'buzzard_tuck',3,0,0,0,0,2,1,224,23,0);
INSERT INTO `item_weapon` VALUES (17697,'mighty_talwar',3,0,0,0,0,2,1,240,40,0);
INSERT INTO `item_weapon` VALUES (17698,'princely_sword',3,0,0,0,0,2,1,264,47,0);
INSERT INTO `item_weapon` VALUES (17699,'dissector',3,0,0,0,0,2,1,231,23,500);
INSERT INTO `item_weapon` VALUES (17700,'durandal',3,0,0,0,0,2,1,240,40,0);
INSERT INTO `item_weapon` VALUES (17701,'shotel',3,0,0,0,0,2,1,288,30,0);
INSERT INTO `item_weapon` VALUES (17702,'shotel_+1',3,0,0,0,0,2,1,280,31,0);
INSERT INTO `item_weapon` VALUES (17703,'pealing_anelace',3,0,0,0,0,2,1,233,39,0);
INSERT INTO `item_weapon` VALUES (17704,'vulcan_sword',3,0,0,0,0,2,1,225,15,0);
INSERT INTO `item_weapon` VALUES (17705,'vulcan_degen',3,0,0,0,0,1,1,224,22,0);
INSERT INTO `item_weapon` VALUES (17706,'vulcan_blade',3,0,0,0,0,2,1,236,30,0);
INSERT INTO `item_weapon` VALUES (17707,'martial_anelace',3,0,0,0,0,2,1,240,39,0);
INSERT INTO `item_weapon` VALUES (17708,'auriga_xiphos',3,0,0,0,0,2,1,224,17,0);
INSERT INTO `item_weapon` VALUES (17709,'swan_bilbo',3,0,0,0,0,3,1,240,36,0);
INSERT INTO `item_weapon` VALUES (17710,'justice_sword',3,0,0,0,0,2,1,236,34,0);
INSERT INTO `item_weapon` VALUES (17711,'shivas_shotel',3,0,0,0,0,2,1,288,45,0);
INSERT INTO `item_weapon` VALUES (17712,'kaskara_+1',3,0,0,0,0,2,1,257,45,0);
INSERT INTO `item_weapon` VALUES (17713,'macuahuitl',3,0,0,0,0,2,1,233,36,0);
INSERT INTO `item_weapon` VALUES (17714,'macuahuitl_+1',3,0,0,0,0,2,1,227,37,0);
INSERT INTO `item_weapon` VALUES (17715,'storm_tulwar',3,0,0,0,0,2,1,236,40,0);
INSERT INTO `item_weapon` VALUES (17716,'macuahuitl_-1',3,0,0,0,0,2,1,233,10,0);
INSERT INTO `item_weapon` VALUES (17717,'immortals_scimitar',3,0,0,0,0,2,1,236,26,0);
INSERT INTO `item_weapon` VALUES (17718,'leech_scimitar',3,0,0,0,0,2,1,236,38,0);
INSERT INTO `item_weapon` VALUES (17719,'mensur_epee',3,0,0,0,0,1,1,224,47,0); -- Base Dmg 47 instead of 39 because of -2 dmg per party member handled in item_latents
INSERT INTO `item_weapon` VALUES (17720,'company_fleuret',3,0,0,0,0,1,1,224,36,0);
INSERT INTO `item_weapon` VALUES (17721,'sanguine_sword',3,0,0,0,0,2,1,240,41,0);
INSERT INTO `item_weapon` VALUES (17722,'phantom_fleuret',3,0,0,0,0,1,1,224,36,0);
INSERT INTO `item_weapon` VALUES (17723,'singh_kilij',3,0,0,0,0,2,1,236,37,0);
INSERT INTO `item_weapon` VALUES (17724,'darksteel_kilij',3,0,0,0,0,2,1,259,35,0);
INSERT INTO `item_weapon` VALUES (17725,'darksteel_kilij_+1',3,0,0,0,0,2,1,251,36,0);
INSERT INTO `item_weapon` VALUES (17726,'immortals_shotel',3,0,0,0,0,2,1,236,32,0);
INSERT INTO `item_weapon` VALUES (17727,'adaman_kilij',3,0,0,0,0,2,1,236,41,0);
INSERT INTO `item_weapon` VALUES (17728,'adaman_kilij_+1',3,0,0,0,0,2,1,229,42,0);
INSERT INTO `item_weapon` VALUES (17729,'vermin_slayer',3,0,0,0,0,2,1,259,35,0);
INSERT INTO `item_weapon` VALUES (17730,'insect_slayer',3,0,0,0,0,2,1,251,36,0);
INSERT INTO `item_weapon` VALUES (17731,'aquan_slayer',3,0,0,0,0,2,1,259,35,0);
INSERT INTO `item_weapon` VALUES (17732,'marine_slayer',3,0,0,0,0,2,1,251,36,0);
INSERT INTO `item_weapon` VALUES (17733,'dragon_slayer',3,0,0,0,0,2,1,236,41,0);
INSERT INTO `item_weapon` VALUES (17734,'wyrm_slayer',3,0,0,0,0,2,1,229,42,0);
INSERT INTO `item_weapon` VALUES (17735,'demon_slayer',3,0,0,0,0,2,1,236,41,0);
INSERT INTO `item_weapon` VALUES (17736,'devil_slayer',3,0,0,0,0,2,1,229,42,0);
INSERT INTO `item_weapon` VALUES (17737,'corsairs_scimitar',3,0,0,0,0,2,1,224,38,0);
INSERT INTO `item_weapon` VALUES (17738,'hauteclaire',3,0,0,0,0,2,1,240,46,0);
INSERT INTO `item_weapon` VALUES (17739,'steel_kilij',3,0,0,0,0,2,1,236,21,0);
INSERT INTO `item_weapon` VALUES (17740,'steel_kilij_+1',3,0,0,0,0,2,1,229,22,0);
INSERT INTO `item_weapon` VALUES (17741,'perdu_hanger',3,0,0,0,0,2,1,225,38,0);
INSERT INTO `item_weapon` VALUES (17742,'vorpal_sword',3,0,0,0,0,1,1,224,39,250);
INSERT INTO `item_weapon` VALUES (17743,'wightslayer',3,0,0,0,0,2,1,236,41,250);
INSERT INTO `item_weapon` VALUES (17744,'brave_blade',3,0,0,0,0,2,1,264,44,250);
INSERT INTO `item_weapon` VALUES (17745,'hofud',3,0,0,0,0,2,1,236,42,0);
INSERT INTO `item_weapon` VALUES (17746,'cermet_kilij',3,0,0,0,0,2,1,236,30,0);
INSERT INTO `item_weapon` VALUES (17747,'cermet_kilij_+1',3,0,0,0,0,2,1,229,31,0);
INSERT INTO `item_weapon` VALUES (17748,'ibushi_shinai',3,0,0,0,0,2,1,228,1,0);
INSERT INTO `item_weapon` VALUES (17749,'ibushi_shinai_+1',3,0,0,0,0,2,1,222,2,0);
INSERT INTO `item_weapon` VALUES (17750,'anthos_xiphos',3,0,0,0,0,2,1,228,17,0);
INSERT INTO `item_weapon` VALUES (17751,'fragarach',3,0,0,0,0,2,1,240,44,0);
INSERT INTO `item_weapon` VALUES (17753,'organics',3,0,0,0,0,2,1,264,48,0);
INSERT INTO `item_weapon` VALUES (17754,'sylphid_epee',3,0,0,0,0,1,1,224,39,0);
INSERT INTO `item_weapon` VALUES (17755,'beast_slayer',3,0,0,0,0,2,1,236,42,0);
INSERT INTO `item_weapon` VALUES (17756,'sinfender',3,0,0,0,0,2,1,228,38,0);
INSERT INTO `item_weapon` VALUES (17757,'merveilleuse',3,0,0,0,0,2,1,224,36,0);
INSERT INTO `item_weapon` VALUES (17758,'ruler',3,0,0,0,0,2,1,264,44,0);
INSERT INTO `item_weapon` VALUES (17759,'koggelmander',3,0,0,0,0,2,1,224,43,0);
INSERT INTO `item_weapon` VALUES (17760,'buc._scimitar',3,0,0,0,0,2,1,236,20,0);
INSERT INTO `item_weapon` VALUES (17761,'oberons_rapier',3,0,0,0,0,1,1,224,30,0);
INSERT INTO `item_weapon` VALUES (17762,'erlkings_sword',3,0,0,0,0,2,1,233,34,0);
INSERT INTO `item_weapon` VALUES (17763,'erlkings_blade',3,0,0,0,0,2,1,236,33,0);
INSERT INTO `item_weapon` VALUES (17764,'trainee_sword',3,0,0,0,0,2,1,240,1,0);
INSERT INTO `item_weapon` VALUES (17765,'concordia',3,0,0,0,0,2,1,268,46,0);
INSERT INTO `item_weapon` VALUES (17766,'lyft_scimitar',3,0,0,0,0,2,1,240,41,0);
INSERT INTO `item_weapon` VALUES (17767,'chipped_scimitar',3,0,0,0,0,2,1,236,1,0);
INSERT INTO `item_weapon` VALUES (17768,'yoto_+1',9,0,0,0,0,2,1,227,26,0);
INSERT INTO `item_weapon` VALUES (17769,'kororito_+1',9,0,0,0,0,2,1,227,35,0);
INSERT INTO `item_weapon` VALUES (17770,'mamushito_+1',9,0,0,0,0,2,1,227,38,0);
INSERT INTO `item_weapon` VALUES (17771,'anju',9,0,0,0,0,2,1,216,21,0);
INSERT INTO `item_weapon` VALUES (17772,'zushio',9,0,0,0,0,2,1,238,23,0);
INSERT INTO `item_weapon` VALUES (17773,'kodachi_of_trials',9,0,0,0,0,2,1,227,33,300);
INSERT INTO `item_weapon` VALUES (17774,'shiranui',9,0,0,0,0,2,1,227,37,0);
INSERT INTO `item_weapon` VALUES (17775,'fukuro',9,0,0,0,0,2,1,190,15,0);
INSERT INTO `item_weapon` VALUES (17776,'hibari',9,0,0,0,0,2,1,190,13,0);
INSERT INTO `item_weapon` VALUES (17777,'hibari_+1',9,0,0,0,0,2,1,185,14,0);
INSERT INTO `item_weapon` VALUES (17778,'muketsu',9,0,0,0,0,2,1,227,26,0);
INSERT INTO `item_weapon` VALUES (17779,'muketsu_+1',9,0,0,0,0,2,1,222,27,0);
INSERT INTO `item_weapon` VALUES (17780,'kyofu',9,0,0,0,0,2,1,227,11,0);
INSERT INTO `item_weapon` VALUES (17781,'kyofu_+1',9,0,0,0,0,2,1,222,12,0);
INSERT INTO `item_weapon` VALUES (17782,'reppu',9,0,0,0,0,2,1,227,19,0);
INSERT INTO `item_weapon` VALUES (17783,'reppu_+1',9,0,0,0,0,2,1,222,20,0);
INSERT INTO `item_weapon` VALUES (17784,'keppu',9,0,0,0,0,2,1,227,26,0);
INSERT INTO `item_weapon` VALUES (17785,'keppu_+1',9,0,0,0,0,2,1,222,27,0);
INSERT INTO `item_weapon` VALUES (17786,'ganko',9,0,0,0,0,2,1,227,12,0);
INSERT INTO `item_weapon` VALUES (17787,'ohaguro',9,0,0,0,0,2,1,195,20,0);
INSERT INTO `item_weapon` VALUES (17788,'sairen',9,0,0,0,0,2,1,238,31,0);
INSERT INTO `item_weapon` VALUES (17789,'unsho',9,0,0,0,0,2,1,201,31,0);
INSERT INTO `item_weapon` VALUES (17790,'unji',9,0,0,0,0,2,1,201,32,0);
INSERT INTO `item_weapon` VALUES (17791,'rai_kunimitsu',9,0,0,0,0,2,1,227,34,0);
INSERT INTO `item_weapon` VALUES (17792,'nikkariaoe',9,0,0,0,0,2,1,232,19,0);
INSERT INTO `item_weapon` VALUES (17793,'senjuinrikio',9,0,0,0,0,2,1,227,25,500);
INSERT INTO `item_weapon` VALUES (17794,'niokiyotsuna',9,0,0,0,0,2,1,227,19,0);
INSERT INTO `item_weapon` VALUES (17795,'sai',9,0,0,0,0,2,1,242,28,0);
INSERT INTO `item_weapon` VALUES (17796,'sai_+1',9,0,0,0,0,2,1,234,29,0);
INSERT INTO `item_weapon` VALUES (17797,'seito',9,0,0,0,0,2,1,232,11,0);
INSERT INTO `item_weapon` VALUES (17798,'shamo',9,0,0,0,0,2,1,232,33,0);
INSERT INTO `item_weapon` VALUES (17799,'imanotsurugi',9,0,0,0,0,2,1,227,35,0);
INSERT INTO `item_weapon` VALUES (17800,'hosodachi_+1',10,0,0,0,0,2,1,414,52,0);
INSERT INTO `item_weapon` VALUES (17801,'kikugosaku',10,0,0,0,0,2,1,480,111,0);
INSERT INTO `item_weapon` VALUES (17802,'kiku-ichimonji',10,0,0,0,0,2,1,450,66,0);
INSERT INTO `item_weapon` VALUES (17803,'zanbato_+1',10,0,0,0,0,2,1,450,74,0);
INSERT INTO `item_weapon` VALUES (17804,'ushikirimaru',10,0,0,0,0,2,1,450,82,0);
INSERT INTO `item_weapon` VALUES (17805,'kazaridachi_+1',10,0,0,0,0,2,1,437,77,0);
INSERT INTO `item_weapon` VALUES (17806,'asa-arashi',10,0,0,0,0,2,1,450,105,0);
INSERT INTO `item_weapon` VALUES (17807,'gld.msk._uchigat.',10,0,0,0,0,2,1,399,66,0);
INSERT INTO `item_weapon` VALUES (17808,'scathacha',10,0,0,0,0,2,1,420,91,0);
INSERT INTO `item_weapon` VALUES (17809,'mumeito',10,0,0,0,0,2,1,420,12,0);
INSERT INTO `item_weapon` VALUES (17810,'futsuno_mitama',10,0,0,0,0,2,1,480,84,0);
INSERT INTO `item_weapon` VALUES (17811,'katayama',10,0,0,0,0,2,1,450,28,0);
INSERT INTO `item_weapon` VALUES (17812,'magoroku',10,0,0,0,0,2,1,450,56,0);
INSERT INTO `item_weapon` VALUES (17813,'soboro_sukehiro',10,0,0,0,0,2,3,450,40,0);
INSERT INTO `item_weapon` VALUES (17814,'raikiri',10,0,0,0,0,2,1,437,69,0);
INSERT INTO `item_weapon` VALUES (17815,'tachi_of_trials',10,0,0,0,0,2,1,450,76,300);
INSERT INTO `item_weapon` VALUES (17816,'kotetsu_+1',10,0,0,0,0,2,1,450,78,0);
INSERT INTO `item_weapon` VALUES (17817,'shinkotetsu',10,0,0,0,0,2,1,436,79,0);
INSERT INTO `item_weapon` VALUES (17818,'kanesada_+1',10,0,0,0,0,2,1,420,68,0);
INSERT INTO `item_weapon` VALUES (17819,'shinkanesada',10,0,0,0,0,2,1,407,69,0);
INSERT INTO `item_weapon` VALUES (17820,'gunromaru',10,0,0,0,0,2,1,450,33,0);
INSERT INTO `item_weapon` VALUES (17821,'kagehide',10,0,0,0,0,2,1,420,54,0);
INSERT INTO `item_weapon` VALUES (17822,'omokage',10,0,0,0,0,2,1,420,66,0);
INSERT INTO `item_weapon` VALUES (17823,'shinsoku',10,0,0,0,0,2,1,450,80,0);
INSERT INTO `item_weapon` VALUES (17824,'nukemaru',10,0,0,0,0,2,1,450,77,0);
INSERT INTO `item_weapon` VALUES (17825,'honebami',10,0,0,0,0,3,1,420,68,0);
INSERT INTO `item_weapon` VALUES (17826,'messhikimaru',10,0,0,0,0,2,1,450,76,0);
INSERT INTO `item_weapon` VALUES (17827,'michishiba',10,0,0,0,0,2,1,420,65,500);
INSERT INTO `item_weapon` VALUES (17828,'koen',10,0,0,0,0,2,1,463,47,0);
INSERT INTO `item_weapon` VALUES (17829,'hagun',10,0,0,0,0,2,1,450,75,0);
INSERT INTO `item_weapon` VALUES (17830,'wooden_katana',10,0,0,0,0,2,1,450,1,0);
INSERT INTO `item_weapon` VALUES (17831,'hardwood_katana',10,0,0,0,0,2,1,450,5,0);
INSERT INTO `item_weapon` VALUES (17832,'shofar_+1',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17833,'ebony_harp_+1',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17834,'mythic_harp_+1',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17835,'san_dorian_horn',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17836,'kingdom_horn',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17837,'cyt._anglica_+1',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17838,'harlequins_horn',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17839,'military_harp',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17840,'angel_lyre',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17841,'nursemaids_harp',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17842,'sorrowful_harp',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17843,'oliphant',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17844,'flute_+2',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17845,'traversiere_+2',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17846,'cornette_+2',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17847,'crumhorn_+2',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17848,'ebony_harp_+2',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17849,'hellish_bugle',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17850,'hellish_bugle_+1',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17851,'storm_fife',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17852,'requiem_flute',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17853,'iron_ram_horn',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17854,'cradle_horn',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17855,'ney',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17856,'syrinx',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17857,'animator_+1',0,10,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17858,'turbo_animator',0,10,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17859,'animator',0,10,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (17860,'carrot_broth',0,22,0,0,0,1,1,2295,257,0);
INSERT INTO `item_weapon` VALUES (17861,'f._carrot_broth',0,37,0,0,0,2,1,2294,258,0);
INSERT INTO `item_weapon` VALUES (17862,'bug_broth',0,31,0,0,0,0,1,2293,515,0);
INSERT INTO `item_weapon` VALUES (17863,'qdv._bug_broth',0,41,0,0,0,0,1,2292,516,0);
INSERT INTO `item_weapon` VALUES (17864,'herbal_broth',0,21,0,0,0,5,1,2291,773,0);
INSERT INTO `item_weapon` VALUES (17865,'s._herbal_broth',0,36,0,0,0,6,1,2290,774,0);
INSERT INTO `item_weapon` VALUES (17866,'carrion_broth',0,30,0,0,0,7,1,2289,1031,0);
INSERT INTO `item_weapon` VALUES (17867,'c._carrion_broth',0,40,0,0,0,8,1,2288,1032,0);
INSERT INTO `item_weapon` VALUES (17868,'humus',0,28,0,0,0,9,1,2287,1289,0);
INSERT INTO `item_weapon` VALUES (17869,'rich_humus',0,38,0,0,0,10,1,2286,1290,0);
INSERT INTO `item_weapon` VALUES (17870,'meat_broth',0,27,0,0,0,11,1,2285,1547,0);
INSERT INTO `item_weapon` VALUES (17871,'w._meat_broth',0,39,0,0,0,12,1,2284,1548,0);
INSERT INTO `item_weapon` VALUES (17872,'tree_sap',0,33,0,0,0,13,1,2283,1805,0);
INSERT INTO `item_weapon` VALUES (17873,'scarlet_sap',0,45,0,0,0,14,1,2282,1806,0);
INSERT INTO `item_weapon` VALUES (17874,'cng._brain_broth',0,49,0,0,0,15,1,2280,3855,0);
INSERT INTO `item_weapon` VALUES (17875,'rzr._brain_broth',0,50,0,0,0,16,1,2281,5392,0);
INSERT INTO `item_weapon` VALUES (17876,'fish_broth',0,23,0,0,0,17,1,2279,2065,0);
INSERT INTO `item_weapon` VALUES (17877,'fish_oil_broth',0,24,0,0,0,18,1,2278,2066,0);
INSERT INTO `item_weapon` VALUES (17878,'l._carrot_broth',0,51,0,0,0,19,1,2277,4115,0);
INSERT INTO `item_weapon` VALUES (17879,'c._plasma_broth',0,52,0,0,0,20,1,2276,4884,0);
INSERT INTO `item_weapon` VALUES (17880,'seedbed_soil',0,32,0,0,0,21,1,2274,2325,0);
INSERT INTO `item_weapon` VALUES (17881,'deepbed_soil',0,53,0,0,0,0,1,2275,2326,0);
INSERT INTO `item_weapon` VALUES (17882,'alchemist_water',0,25,0,0,0,23,1,2273,1303,0);
INSERT INTO `item_weapon` VALUES (17883,'mlw._bird_broth',0,54,0,0,0,24,1,2272,5144,0);
INSERT INTO `item_weapon` VALUES (17884,'sun_water',0,47,0,0,0,25,1,2271,2585,0);
INSERT INTO `item_weapon` VALUES (17885,'grass._broth',0,26,0,0,0,26,1,2270,2842,0);
INSERT INTO `item_weapon` VALUES (17886,'n._grass._broth',0,42,0,0,0,27,1,2269,2843,0);
INSERT INTO `item_weapon` VALUES (17887,'mole_broth',0,29,0,0,0,28,1,2268,3100,0);
INSERT INTO `item_weapon` VALUES (17888,'l._mole_broth',0,43,0,0,0,29,1,2267,3101,0);
INSERT INTO `item_weapon` VALUES (17889,'blood_broth',0,35,0,0,0,30,1,2266,3358,0);
INSERT INTO `item_weapon` VALUES (17890,'c._blood_broth',0,44,0,0,0,31,1,2265,3359,0);
INSERT INTO `item_weapon` VALUES (17891,'antica_broth',0,34,0,0,0,32,1,2264,3616,0);
INSERT INTO `item_weapon` VALUES (17892,'f._antica_broth',0,46,0,0,0,33,1,2263,3617,0);
INSERT INTO `item_weapon` VALUES (17893,'wool_grease',0,55,0,0,0,0,1,2260,4386,0);
INSERT INTO `item_weapon` VALUES (17894,'vermihumus',0,56,0,0,0,0,1,2261,4643,0);
INSERT INTO `item_weapon` VALUES (17895,'d._herbal_broth',0,57,0,0,0,0,1,2262,804,0);
INSERT INTO `item_weapon` VALUES (17896,'gob._bug_broth',0,58,0,0,0,0,1,2257,549,0);
INSERT INTO `item_weapon` VALUES (17897,'b._carrion_broth',0,59,0,0,0,0,1,2258,1062,0);
INSERT INTO `item_weapon` VALUES (17898,'c._grass._broth',0,60,0,0,0,0,1,2259,2855,0);
INSERT INTO `item_weapon` VALUES (17899,'svg._mole_broth',0,61,0,0,0,0,1,2256,3112,0);
INSERT INTO `item_weapon` VALUES (17900,'cl._wheat_broth',0,62,0,0,0,0,1,2254,5673,0);
INSERT INTO `item_weapon` VALUES (17901,'b._carrion_broth',0,63,0,0,0,0,1,2255,5930,0);
INSERT INTO `item_weapon` VALUES (17902,'lucky_broth',0,64,0,0,0,0,1,2250,6187,0);
INSERT INTO `item_weapon` VALUES (17903,'shadowy_broth',0,65,0,0,0,0,1,2251,6444,0);
INSERT INTO `item_weapon` VALUES (17904,'briny_broth',0,66,0,0,0,0,1,2252,6701,0);
INSERT INTO `item_weapon` VALUES (17905,'wormy_broth',0,67,0,0,0,0,1,2253,6958,0);
INSERT INTO `item_weapon` VALUES (17906,'auroral_broth',0,68,0,0,0,0,1,2249,7215,0);
INSERT INTO `item_weapon` VALUES (17907,'swirling_broth',0,118,0,0,0,0,1,2247,304,0);
INSERT INTO `item_weapon` VALUES (17908,'shimmering_broth',0,110,0,0,0,0,1,2246,2097,0);
INSERT INTO `item_weapon` VALUES (17909,'spicy_broth',0,112,0,0,0,0,1,2245,7474,0);
INSERT INTO `item_weapon` VALUES (17910,'trans._broth',0,120,0,0,0,0,1,2248,2099,0);
INSERT INTO `item_weapon` VALUES (17911,'salubrious_broth',0,108,0,0,0,0,1,2242,7732,0);
INSERT INTO `item_weapon` VALUES (17912,'fizzy_broth',0,90,0,0,0,0,1,2243,7989,0);
INSERT INTO `item_weapon` VALUES (17913,'saline_broth',0,105,0,0,0,0,1,2241,4662,0);
INSERT INTO `item_weapon` VALUES (17914,'wispy_broth',0,125,0,0,0,0,1,2244,6967,0);
INSERT INTO `item_weapon` VALUES (17915,'vis._broth',0,119,0,0,0,0,1,2240,312,0);
INSERT INTO `item_weapon` VALUES (17916,'ferm._broth',0,111,0,0,0,0,1,2239,2105,0);
INSERT INTO `item_weapon` VALUES (17917,'bubbly_broth',0,113,0,0,0,0,1,2238,7482,0);
INSERT INTO `item_weapon` VALUES (17918,'windy_greens',0,109,0,0,0,0,1,2236,7739,0);
INSERT INTO `item_weapon` VALUES (17919,'tant._broth',0,91,0,0,0,0,1,2237,7996,0);
INSERT INTO `item_weapon` VALUES (17920,'meaty_broth',0,97,0,0,0,0,1,2228,1603,0);
INSERT INTO `item_weapon` VALUES (17921,'muddy_broth',0,98,0,0,0,0,1,2229,4420,0);
INSERT INTO `item_weapon` VALUES (17922,'blackwater_broth',0,79,0,0,0,0,1,2227,8517,0);
INSERT INTO `item_weapon` VALUES (17923,'deluxe_animator',0,10,0,0,0,0,1,2232,1,0);
INSERT INTO `item_weapon` VALUES (17924,'tungi',5,0,0,0,0,2,1,260,41,0);
INSERT INTO `item_weapon` VALUES (17925,'fransisca',5,0,0,0,0,2,1,288,44,0);
INSERT INTO `item_weapon` VALUES (17926,'acha_darmas',5,0,0,0,0,2,1,288,46,0);
INSERT INTO `item_weapon` VALUES (17927,'lohar',5,0,0,0,0,2,1,312,47,0);
INSERT INTO `item_weapon` VALUES (17928,'juggernaut',5,0,0,0,0,2,1,288,46,0);
INSERT INTO `item_weapon` VALUES (17929,'bastokan_axe',5,0,0,0,0,2,1,268,14,0);
INSERT INTO `item_weapon` VALUES (17930,'republic_axe',5,0,0,0,0,2,1,260,15,0);
INSERT INTO `item_weapon` VALUES (17931,'cmb.cst._axe_+1',5,0,0,0,0,2,1,272,34,0);
INSERT INTO `item_weapon` VALUES (17932,'cmb.cst._axe_+2',5,0,0,0,0,2,1,264,35,0);
INSERT INTO `item_weapon` VALUES (17933,'pick_of_trials',5,0,0,0,0,2,1,312,46,300);
INSERT INTO `item_weapon` VALUES (17934,'rsv.cpt._pick',5,0,0,0,0,2,1,276,46,0);
INSERT INTO `item_weapon` VALUES (17935,'tabarzin_+1',5,0,0,0,0,2,1,280,50,0);
INSERT INTO `item_weapon` VALUES (17936,'de_saintres_axe',5,0,0,0,0,2,1,288,28,0);
INSERT INTO `item_weapon` VALUES (17937,'leopard_axe',5,0,0,0,0,2,1,288,49,0);
INSERT INTO `item_weapon` VALUES (17938,'woodvilles_axe',5,0,0,0,0,2,1,288,50,0);
INSERT INTO `item_weapon` VALUES (17939,'kriegsbeil',5,0,0,0,0,2,1,276,48,0);
INSERT INTO `item_weapon` VALUES (17940,'military_pick',5,0,0,0,0,2,1,260,24,0);
INSERT INTO `item_weapon` VALUES (17941,'mighty_pick',5,0,0,0,0,2,1,312,47,0);
INSERT INTO `item_weapon` VALUES (17942,'tomahawk',5,0,0,0,0,2,1,340,23,0);
INSERT INTO `item_weapon` VALUES (17943,'tomahawk_+1',5,0,0,0,0,2,1,333,24,0);
INSERT INTO `item_weapon` VALUES (17944,'retributor',5,0,0,0,0,2,1,312,33,500);
INSERT INTO `item_weapon` VALUES (17945,'martial_axe',5,0,0,0,0,2,1,276,46,0);
INSERT INTO `item_weapon` VALUES (17946,'maneater',5,0,0,0,0,2,1,276,43,0);
INSERT INTO `item_weapon` VALUES (17947,'garde_pick',5,0,0,0,0,2,1,312,23,0);
INSERT INTO `item_weapon` VALUES (17948,'temperance_axe',5,0,0,0,0,2,1,276,39,0);
INSERT INTO `item_weapon` VALUES (17949,'furnace_tabarzin',5,0,0,0,0,2,1,288,49,0);
INSERT INTO `item_weapon` VALUES (17950,'marid_ancus',5,0,0,0,0,2,1,276,45,0);
INSERT INTO `item_weapon` VALUES (17951,'storm_tabar',5,0,0,0,0,2,1,288,49,0);
INSERT INTO `item_weapon` VALUES (17952,'sirius_axe',5,0,0,0,0,2,1,288,43,0);
INSERT INTO `item_weapon` VALUES (17953,'zoraal_jas_axe',5,0,0,0,0,2,1,276,46,0);
INSERT INTO `item_weapon` VALUES (17954,'jolt_axe',5,0,0,0,0,2,1,276,16,0);
INSERT INTO `item_weapon` VALUES (17955,'plain_pick',5,0,0,0,0,2,1,312,26,0);
INSERT INTO `item_weapon` VALUES (17956,'double_axe',5,0,0,0,0,2,1,312,46,250);
INSERT INTO `item_weapon` VALUES (17957,'navy_axe',5,0,0,0,0,2,1,276,29,0);
INSERT INTO `item_weapon` VALUES (17958,'iron_ram_pick',5,0,0,0,0,2,1,268,47,0);
INSERT INTO `item_weapon` VALUES (17959,'viperine_pick',5,0,0,0,0,2,1,312,42,0);
INSERT INTO `item_weapon` VALUES (17960,'labrys',5,0,0,0,0,2,1,288,45,0);
INSERT INTO `item_weapon` VALUES (17961,'lion_tamer',5,0,0,0,0,2,1,276,44,0);
INSERT INTO `item_weapon` VALUES (17962,'fleetwing',5,0,0,0,0,2,1,276,45,0);
INSERT INTO `item_weapon` VALUES (17963,'rainmaker',5,0,0,0,0,2,1,276,45,0);
INSERT INTO `item_weapon` VALUES (17964,'barkborer',5,0,0,0,0,2,1,288,49,0);
INSERT INTO `item_weapon` VALUES (17965,'sirocco_axe',5,0,0,0,0,2,1,258,41,0);
INSERT INTO `item_weapon` VALUES (17966,'erlkings_tabar',5,0,0,0,0,2,1,288,41,0);
INSERT INTO `item_weapon` VALUES (17967,'felling_axe',5,0,0,0,0,2,1,276,13,0);
INSERT INTO `item_weapon` VALUES (17968,'veldt_axe',5,0,0,0,0,2,1,276,27,0);
INSERT INTO `item_weapon` VALUES (17969,'fendoir',5,0,0,0,0,2,2,288,14,0);
INSERT INTO `item_weapon` VALUES (17970,'lyft_tabar',5,0,0,0,0,2,1,288,50,0);
INSERT INTO `item_weapon` VALUES (17971,'tartaglia',5,0,0,0,0,2,1,276,34,0);
INSERT INTO `item_weapon` VALUES (17972,'san._dagger',2,0,0,0,0,1,1,176,13,0);
INSERT INTO `item_weapon` VALUES (17973,'kingdom_dagger',2,0,0,0,0,1,1,171,14,0);
INSERT INTO `item_weapon` VALUES (17974,'bastokan_dagger',2,0,0,0,0,1,1,173,11,0);
INSERT INTO `item_weapon` VALUES (17975,'republic_dagger',2,0,0,0,0,1,1,168,12,0);
INSERT INTO `item_weapon` VALUES (17976,'windurstian_knife',2,0,0,0,0,1,1,185,12,0);
INSERT INTO `item_weapon` VALUES (17977,'federation_knife',2,0,0,0,0,1,1,180,13,0);
INSERT INTO `item_weapon` VALUES (17978,'windurstian_kukri',2,0,0,0,0,1,1,188,14,0);
INSERT INTO `item_weapon` VALUES (17979,'federation_kukri',2,0,0,0,0,1,1,182,15,0);
INSERT INTO `item_weapon` VALUES (17980,'hornetneedle',2,0,0,0,0,1,1,150,16,0);
INSERT INTO `item_weapon` VALUES (17981,'bano_del_sol',2,0,0,0,0,1,1,178,20,0);
INSERT INTO `item_weapon` VALUES (17982,'kard',2,0,0,0,0,1,1,190,25,0);
INSERT INTO `item_weapon` VALUES (17983,'valiant_knife',2,0,0,0,0,1,1,195,24,0);
INSERT INTO `item_weapon` VALUES (17984,'spark_dagger',2,0,0,0,0,1,1,183,7,0);
INSERT INTO `item_weapon` VALUES (17985,'spark_dagger_+1',2,0,0,0,0,1,1,178,8,0);
INSERT INTO `item_weapon` VALUES (17986,'spark_baselard',2,0,0,0,0,1,1,186,13,0);
INSERT INTO `item_weapon` VALUES (17987,'spark_baselard_+1',2,0,0,0,0,1,1,181,14,0);
INSERT INTO `item_weapon` VALUES (17988,'spark_kris',2,0,0,0,0,1,1,202,22,0);
INSERT INTO `item_weapon` VALUES (17989,'spark_kris_+1',2,0,0,0,0,1,1,196,23,0);
INSERT INTO `item_weapon` VALUES (17990,'cmb.cst.dagger_+1',2,0,0,0,0,1,1,187,16,0);
INSERT INTO `item_weapon` VALUES (17991,'cmb.cst.dagger_+2',2,0,0,0,0,1,1,182,17,0);
INSERT INTO `item_weapon` VALUES (17992,'tritons_dagger',2,0,0,0,0,1,1,178,21,0);
INSERT INTO `item_weapon` VALUES (17993,'platoon_dagger',2,0,0,0,0,1,1,150,8,0);
INSERT INTO `item_weapon` VALUES (17994,'calveleys_dagger',2,0,0,0,0,1,1,183,14,0);
INSERT INTO `item_weapon` VALUES (17995,'jongleurs_dagger',2,0,0,0,0,1,1,183,14,0);
INSERT INTO `item_weapon` VALUES (17996,'stylet',2,0,0,0,0,1,1,195,31,0);
INSERT INTO `item_weapon` VALUES (17997,'argent_dagger',2,0,0,0,0,1,1,200,22,0);
INSERT INTO `item_weapon` VALUES (17998,'thanatos_baselard',2,0,0,0,0,1,1,191,28,0);
INSERT INTO `item_weapon` VALUES (17999,'taillefers_dagger',2,0,0,0,0,1,1,187,27,0);
INSERT INTO `item_weapon` VALUES (18000,'mighty_knife',2,0,0,0,0,1,1,200,28,0);
INSERT INTO `item_weapon` VALUES (18001,'harpe',2,0,0,0,0,1,1,210,35,0);
INSERT INTO `item_weapon` VALUES (18002,'perseuss_harpe',2,0,0,0,0,1,1,210,37,0);
INSERT INTO `item_weapon` VALUES (18003,'swordbreaker',2,0,0,0,0,1,1,200,27,250);
INSERT INTO `item_weapon` VALUES (18004,'trailers_kukri',2,0,0,0,0,1,1,195,19,0);
INSERT INTO `item_weapon` VALUES (18005,'heart_snatcher',2,0,0,0,0,1,1,205,15,500);
INSERT INTO `item_weapon` VALUES (18006,'hoplites_harpe',2,0,0,0,0,1,1,210,32,0);
INSERT INTO `item_weapon` VALUES (18007,'chiroptera_dagger',2,0,0,0,0,2,1,192,13,0);
INSERT INTO `item_weapon` VALUES (18008,'hushed_dagger',2,0,0,0,0,1,1,188,6,0);
INSERT INTO `item_weapon` VALUES (18009,'martial_knife',2,0,0,0,0,1,1,186,27,0);
INSERT INTO `item_weapon` VALUES (18010,'melt_dagger',2,0,0,0,0,1,1,183,10,0);
INSERT INTO `item_weapon` VALUES (18011,'melt_knife',2,0,0,0,0,1,1,195,12,0);
INSERT INTO `item_weapon` VALUES (18012,'melt_baselard',2,0,0,0,0,1,1,186,14,0);
INSERT INTO `item_weapon` VALUES (18013,'melt_kukri',2,0,0,0,0,1,1,200,14,0);
INSERT INTO `item_weapon` VALUES (18014,'odorous_knife',2,0,0,0,0,1,1,200,17,0);
INSERT INTO `item_weapon` VALUES (18015,'blau_dolch',2,0,0,0,0,1,1,178,26,0);
INSERT INTO `item_weapon` VALUES (18016,'odorous_knife_+1',2,0,0,0,0,1,1,190,19,0);
INSERT INTO `item_weapon` VALUES (18017,'asn._jambiya',2,0,0,0,0,1,1,201,30,0);
INSERT INTO `item_weapon` VALUES (18018,'sirocco_kukri',2,0,0,0,0,1,1,150,26,0);
INSERT INTO `item_weapon` VALUES (18019,'xs_knife',2,0,0,0,0,1,1,201,34,0);
INSERT INTO `item_weapon` VALUES (18020,'mercurial_kris',2,0,0,0,0,1,3,192,8,0);
INSERT INTO `item_weapon` VALUES (18021,'titans_baselarde',2,0,0,0,0,1,1,186,28,0);
INSERT INTO `item_weapon` VALUES (18022,'adaman_kris_+1',2,0,0,0,0,1,1,187,24,0);
INSERT INTO `item_weapon` VALUES (18023,'jambiya',2,0,0,0,0,1,1,201,33,0);
INSERT INTO `item_weapon` VALUES (18024,'jambiya_+1',2,0,0,0,0,1,1,194,34,0);
INSERT INTO `item_weapon` VALUES (18025,'khanjar',2,0,0,0,0,1,1,192,27,0);
INSERT INTO `item_weapon` VALUES (18026,'magnet_knife',2,0,0,0,0,1,1,201,32,0);
INSERT INTO `item_weapon` VALUES (18027,'palladium_dagger',2,0,0,0,0,1,1,201,30,0);
INSERT INTO `item_weapon` VALUES (18028,'matrons_knife',2,0,0,0,0,1,1,195,31,0);
INSERT INTO `item_weapon` VALUES (18029,'piercing_dagger',2,0,0,0,0,1,1,183,5,0);
INSERT INTO `item_weapon` VALUES (18030,'khimaira_jambiya',2,0,0,0,0,1,1,201,33,0);
INSERT INTO `item_weapon` VALUES (18031,'amir_jambiya',2,0,0,0,0,1,1,194,34,0);
INSERT INTO `item_weapon` VALUES (18032,'adder_jambiya',2,0,0,0,0,1,1,201,33,0);
INSERT INTO `item_weapon` VALUES (18033,'adder_jambiya_+1',2,0,0,0,0,1,1,194,34,0);
INSERT INTO `item_weapon` VALUES (18034,'dancing_dagger',2,0,0,0,0,1,1,183,27,250);
INSERT INTO `item_weapon` VALUES (18035,'deathbone_knife',2,0,0,0,0,1,1,195,17,0);
INSERT INTO `item_weapon` VALUES (18036,'win._scythe',7,0,0,0,0,2,1,513,52,0);
INSERT INTO `item_weapon` VALUES (18037,'federation_scythe',7,0,0,0,0,2,1,498,53,0);
INSERT INTO `item_weapon` VALUES (18038,'bastokan_scythe',7,0,0,0,0,2,1,480,28,0);
INSERT INTO `item_weapon` VALUES (18039,'republic_scythe',7,0,0,0,0,2,1,465,29,0);
INSERT INTO `item_weapon` VALUES (18040,'webcutter',7,0,0,0,0,2,1,480,40,0);
INSERT INTO `item_weapon` VALUES (18041,'a_loutrance',7,0,0,0,0,2,1,480,76,0);
INSERT INTO `item_weapon` VALUES (18042,'ascention',7,0,0,0,0,2,1,480,79,0);
INSERT INTO `item_weapon` VALUES (18043,'suzakus_scythe',7,0,0,0,0,2,1,480,88,0);
INSERT INTO `item_weapon` VALUES (18044,'scarecrow_scythe',7,0,0,0,0,2,1,480,86,0);
INSERT INTO `item_weapon` VALUES (18045,'platoon_zaghnal',7,0,0,0,0,2,1,470,34,0);
INSERT INTO `item_weapon` VALUES (18046,'mutilator',7,0,0,0,0,2,1,502,62,0);
INSERT INTO `item_weapon` VALUES (18047,'havoc_scythe',7,0,0,0,0,2,1,513,91,0);
INSERT INTO `item_weapon` VALUES (18048,'king_maker',7,0,0,0,0,2,1,480,85,0);
INSERT INTO `item_weapon` VALUES (18049,'mighty_zaghnal',7,0,0,0,0,2,1,494,86,0);
INSERT INTO `item_weapon` VALUES (18050,'mandibular_sickle',7,0,0,0,0,2,1,501,67,0);
INSERT INTO `item_weapon` VALUES (18051,'antlion_sickle',7,0,0,0,0,2,1,490,68,0);
INSERT INTO `item_weapon` VALUES (18052,'tredecim_scythe',7,0,0,0,0,2,1,528,95,0);
INSERT INTO `item_weapon` VALUES (18053,'gravedigger',7,0,0,0,0,2,1,490,74,500);
INSERT INTO `item_weapon` VALUES (18054,'ivory_sickle',7,0,0,0,0,2,1,501,80,0);
INSERT INTO `item_weapon` VALUES (18055,'ivory_sickle_+1',7,0,0,0,0,2,1,490,81,0);
INSERT INTO `item_weapon` VALUES (18056,'martial_scythe',7,0,0,0,0,2,1,528,92,0);
INSERT INTO `item_weapon` VALUES (18057,'ys_scythe',7,0,0,0,0,2,1,513,92,0);
INSERT INTO `item_weapon` VALUES (18058,'orichalcum_scythe',7,0,0,0,0,2,1,528,97,0);
INSERT INTO `item_weapon` VALUES (18059,'tritons_scythe',7,0,0,0,0,2,1,513,98,0);
INSERT INTO `item_weapon` VALUES (18060,'blizzard_scythe',7,0,0,0,0,2,1,528,97,0);
INSERT INTO `item_weapon` VALUES (18061,'bahamut_zaghnal',7,0,0,0,0,2,3,480,24,0);
INSERT INTO `item_weapon` VALUES (18062,'lucent_scythe',7,0,0,0,0,2,1,528,38,0);
INSERT INTO `item_weapon` VALUES (18063,'garudas_sickle',7,0,0,0,0,2,1,501,90,0);
INSERT INTO `item_weapon` VALUES (18064,'volunt._scythe',7,0,0,0,0,2,1,528,97,0);
INSERT INTO `item_weapon` VALUES (18065,'storm_zaghnal',7,0,0,0,0,2,1,480,87,0);
INSERT INTO `item_weapon` VALUES (18066,'blackjack',7,0,0,0,0,2,1,501,90,0);
INSERT INTO `item_weapon` VALUES (18067,'keen_zaghnal',7,0,0,0,0,2,1,480,25,0);
INSERT INTO `item_weapon` VALUES (18068,'san_dorian_spear',8,0,0,0,0,1,1,385,29,0);
INSERT INTO `item_weapon` VALUES (18069,'kingdom_spear',8,0,0,0,0,1,1,374,30,0);
INSERT INTO `item_weapon` VALUES (18070,'san._halberd',8,0,0,0,0,1,1,385,38,0);
INSERT INTO `item_weapon` VALUES (18071,'kingdom_halberd',8,0,0,0,0,1,1,374,39,0);
INSERT INTO `item_weapon` VALUES (18072,'r.k._lance_+1',8,0,0,0,0,1,1,384,57,0);
INSERT INTO `item_weapon` VALUES (18073,'r.k._lance_+2',8,0,0,0,0,1,1,372,58,0);
INSERT INTO `item_weapon` VALUES (18074,'iron_ram_lance',8,0,0,0,0,1,1,365,70,0);
INSERT INTO `item_weapon` VALUES (18075,'rossignol',8,0,0,0,0,1,1,396,49,0);
INSERT INTO `item_weapon` VALUES (18076,'spark_spear',8,0,0,0,0,1,1,396,25,0);
INSERT INTO `item_weapon` VALUES (18077,'spark_spear_+1',8,0,0,0,0,1,1,385,26,0);
INSERT INTO `item_weapon` VALUES (18078,'spark_lance',8,0,0,0,0,1,1,492,51,0);
INSERT INTO `item_weapon` VALUES (18079,'spark_lance_+1',8,0,0,0,0,1,1,478,52,0);
INSERT INTO `item_weapon` VALUES (18080,'spark_fork',8,0,0,0,0,1,1,396,61,0);
INSERT INTO `item_weapon` VALUES (18081,'spark_fork_+1',8,0,0,0,0,1,1,385,62,0);
INSERT INTO `item_weapon` VALUES (18082,'barchha',8,0,0,0,0,1,1,492,84,0);
INSERT INTO `item_weapon` VALUES (18083,'barchha_+1',8,0,0,0,0,1,1,478,85,0);
INSERT INTO `item_weapon` VALUES (18084,'rune_halberd',8,0,0,0,0,1,1,396,68,0);
INSERT INTO `item_weapon` VALUES (18085,'platoon_lance',8,0,0,0,0,1,1,492,37,0);
INSERT INTO `item_weapon` VALUES (18086,'behourd_lance',8,0,0,0,0,1,1,478,60,0);
INSERT INTO `item_weapon` VALUES (18087,'schwarz_lance',8,0,0,0,0,1,1,551,82,0);
INSERT INTO `item_weapon` VALUES (18088,'dreizack',8,0,0,0,0,1,1,477,87,0);
INSERT INTO `item_weapon` VALUES (18089,'schiltron_spear',8,0,0,0,0,1,1,396,70,0);
INSERT INTO `item_weapon` VALUES (18090,'military_spear',8,0,0,0,0,1,1,374,36,0);
INSERT INTO `item_weapon` VALUES (18091,'mighty_lance',8,0,0,0,0,1,1,507,87,0);
INSERT INTO `item_weapon` VALUES (18092,'bourdonasse',8,0,0,0,0,3,1,478,84,0);
INSERT INTO `item_weapon` VALUES (18093,'couse',8,0,0,0,0,1,1,480,72,0);
INSERT INTO `item_weapon` VALUES (18094,'couse_+1',8,0,0,0,0,1,1,461,73,0);
INSERT INTO `item_weapon` VALUES (18095,'dispel_couse',8,0,0,0,0,1,1,480,72,0);
INSERT INTO `item_weapon` VALUES (18096,'heavy_lance',8,0,0,0,0,1,1,492,80,0);
INSERT INTO `item_weapon` VALUES (18097,'gondo-shizunori',8,0,0,0,0,1,1,480,72,500);
INSERT INTO `item_weapon` VALUES (18098,'martial_lance',8,0,0,0,0,1,1,492,84,0);
INSERT INTO `item_weapon` VALUES (18099,'stone-splitter',8,0,0,0,0,1,1,396,66,0);
INSERT INTO `item_weapon` VALUES (18100,'love_halberd',8,0,0,0,0,1,1,396,60,0);
INSERT INTO `item_weapon` VALUES (18101,'zs_trident',8,0,0,0,0,1,1,507,87,0);
INSERT INTO `item_weapon` VALUES (18102,'pitchfork',8,0,0,0,0,1,1,396,1,0);
INSERT INTO `item_weapon` VALUES (18103,'pitchfork_+1',8,0,0,0,0,1,1,369,2,0);
INSERT INTO `item_weapon` VALUES (18104,'fuscina',8,0,0,0,0,1,1,396,31,0);
INSERT INTO `item_weapon` VALUES (18105,'orichalcum_lance',8,0,0,0,0,1,1,492,92,0);
INSERT INTO `item_weapon` VALUES (18106,'tritons_lance',8,0,0,0,0,1,1,478,93,0);
INSERT INTO `item_weapon` VALUES (18107,'ponderous_lance',8,0,0,0,0,1,1,492,92,0);
INSERT INTO `item_weapon` VALUES (18108,'lucent_lance',8,0,0,0,0,1,1,492,51,0);
INSERT INTO `item_weapon` VALUES (18109,'leviathans_couse',8,0,0,0,0,1,1,480,89,0);
INSERT INTO `item_weapon` VALUES (18110,'mezraq',8,0,0,0,0,1,1,492,93,0);
INSERT INTO `item_weapon` VALUES (18111,'mezraq_+1',8,0,0,0,0,1,1,478,94,0);
INSERT INTO `item_weapon` VALUES (18112,'puk_lance',8,0,0,0,0,1,1,492,84,0);
INSERT INTO `item_weapon` VALUES (18113,'imperial_neza',8,0,0,0,0,1,1,478,92,0);
INSERT INTO `item_weapon` VALUES (18114,'tournament_lance',8,0,0,0,0,1,1,492,91,0);
INSERT INTO `item_weapon` VALUES (18115,'engetsuto',8,0,0,0,0,1,1,480,85,0);
INSERT INTO `item_weapon` VALUES (18116,'engetsuto_+1',8,0,0,0,0,1,1,461,86,0);
INSERT INTO `item_weapon` VALUES (18117,'gimlet_spear',8,0,0,0,0,1,1,396,16,0);
INSERT INTO `item_weapon` VALUES (18118,'dark_mezraq',8,0,0,0,0,1,1,492,81,0);
INSERT INTO `item_weapon` VALUES (18119,'dark_mezraq_+1',8,0,0,0,0,1,1,478,82,0);
INSERT INTO `item_weapon` VALUES (18120,'radiant_lance',8,0,0,0,0,1,1,492,90,250);
INSERT INTO `item_weapon` VALUES (18121,'valkyries_fork',8,0,0,0,0,1,1,492,95,0);
INSERT INTO `item_weapon` VALUES (18122,'broach_lance',8,0,0,0,0,1,1,492,57,0);
INSERT INTO `item_weapon` VALUES (18123,'thalassocrat',8,0,0,0,0,1,1,492,94,0);
INSERT INTO `item_weapon` VALUES (18124,'thalassocrat_+1',8,0,0,0,0,1,1,478,95,0);
INSERT INTO `item_weapon` VALUES (18125,'cletine',8,0,0,0,0,1,1,480,91,0);
INSERT INTO `item_weapon` VALUES (18126,'tomoe',8,0,0,0,0,1,1,480,86,0);
INSERT INTO `item_weapon` VALUES (18127,'achilles_spear',8,0,0,0,0,1,1,346,69,0);
INSERT INTO `item_weapon` VALUES (18128,'skystrider',8,0,0,0,0,1,1,492,93,0);
INSERT INTO `item_weapon` VALUES (18129,'dabo',8,0,0,0,0,1,1,396,71,0);
INSERT INTO `item_weapon` VALUES (18130,'dabo_+1',8,0,0,0,0,1,1,385,72,0);
INSERT INTO `item_weapon` VALUES (18131,'zaide',8,0,0,0,0,1,1,478,93,0);
INSERT INTO `item_weapon` VALUES (18132,'cmb.cst.bmrng_+1',27,0,0,0,0,1,1,286,22,0);
INSERT INTO `item_weapon` VALUES (18133,'cmb.cst.bmrng_+2',27,0,0,0,0,1,1,278,23,0);
INSERT INTO `item_weapon` VALUES (18134,'jr.msk.chakram_+1',27,0,0,0,0,1,1,293,24,0);
INSERT INTO `item_weapon` VALUES (18135,'jr.msk.chakram_+2',27,0,0,0,0,1,1,285,25,0);
INSERT INTO `item_weapon` VALUES (18136,'morion_tathlum',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18137,'holy_ampulla',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18138,'bailathorn',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18139,'bomb_core',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18140,'phtm._tathlum',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18141,'ungur_boomerang',27,0,0,0,0,1,1,220,30,0);
INSERT INTO `item_weapon` VALUES (18142,'shigeto_bow',25,4,0,0,0,1,1,600,75,0);
INSERT INTO `item_weapon` VALUES (18143,'shigeto_bow_+1',25,4,0,0,0,1,1,582,76,0);
INSERT INTO `item_weapon` VALUES (18144,'bow_of_trials',25,0,0,0,0,1,1,360,39,300);
INSERT INTO `item_weapon` VALUES (18145,'mst.cst._bow',25,4,0,0,0,1,1,540,77,0);
INSERT INTO `item_weapon` VALUES (18146,'gun_of_trials',26,1,0,0,0,1,1,600,39,300);
INSERT INTO `item_weapon` VALUES (18147,'culverin_+1',26,2,0,0,0,1,1,737,51,0);
INSERT INTO `item_weapon` VALUES (18148,'acid_bolt',26,0,0,0,0,1,1,192,21,0);
INSERT INTO `item_weapon` VALUES (18149,'sleep_bolt',26,0,0,0,0,1,1,288,1,0);
INSERT INTO `item_weapon` VALUES (18150,'blind_bolt',26,0,0,0,0,1,1,192,18,0);
INSERT INTO `item_weapon` VALUES (18151,'bloody_bolt',26,0,0,0,0,1,1,240,1,0);
INSERT INTO `item_weapon` VALUES (18152,'venom_bolt',26,0,0,0,0,1,1,192,29,0);
INSERT INTO `item_weapon` VALUES (18153,'holy_bolt',26,0,0,0,0,1,1,192,32,0);
INSERT INTO `item_weapon` VALUES (18154,'beetle_arrow',25,0,0,0,0,1,1,90,12,0);
INSERT INTO `item_weapon` VALUES (18155,'scorpion_arrow',25,0,0,0,0,1,1,90,24,0);
INSERT INTO `item_weapon` VALUES (18156,'horn_arrow',25,0,0,0,0,1,1,90,17,0);
INSERT INTO `item_weapon` VALUES (18157,'poison_arrow',25,0,0,0,0,1,1,120,16,0);
INSERT INTO `item_weapon` VALUES (18158,'sleep_arrow',25,0,0,0,0,1,1,90,1,0);
INSERT INTO `item_weapon` VALUES (18159,'demon_arrow',25,0,0,0,0,1,1,90,34,0);
INSERT INTO `item_weapon` VALUES (18160,'spartan_bullet',26,1,0,0,0,1,1,240,1,0);
INSERT INTO `item_weapon` VALUES (18161,'arctic_wind',27,0,0,0,0,1,1,276,250,0);
INSERT INTO `item_weapon` VALUES (18162,'east_wind',27,0,0,0,0,1,1,276,250,0);
INSERT INTO `item_weapon` VALUES (18163,'zephyr',27,0,0,0,0,1,1,276,250,0);
INSERT INTO `item_weapon` VALUES (18164,'antarctic_wind',27,0,0,0,0,1,1,276,250,0);
INSERT INTO `item_weapon` VALUES (18165,'fenrirs_stone',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18166,'happy_egg',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18167,'fortune_egg',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18168,'imperial_egg',27,0,0,0,0,1,1,999,99,0);
INSERT INTO `item_weapon` VALUES (18169,'tsars_egg',27,0,0,0,0,1,1,999,100,0);
INSERT INTO `item_weapon` VALUES (18170,'platoon_edge',27,0,0,0,0,1,1,294,13,0);
INSERT INTO `item_weapon` VALUES (18171,'platoon_disc',27,0,0,0,0,1,1,286,11,0);
INSERT INTO `item_weapon` VALUES (18172,'light_boomerang',27,0,0,0,0,1,1,294,28,0);
INSERT INTO `item_weapon` VALUES (18173,'nokizaru_shuriken',27,3,0,0,0,1,1,192,85,0);
INSERT INTO `item_weapon` VALUES (18174,'mantra_coin',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18175,'optical_needle',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18176,'nazar_bonjuk',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18177,'kakanpu',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18178,'bodkin_arrow',25,0,0,0,0,1,1,90,28,0);
INSERT INTO `item_weapon` VALUES (18180,'goblin_grenade',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18181,'crude_arrow',25,0,0,0,0,1,1,126,7,0);
INSERT INTO `item_weapon` VALUES (18182,'crude_arrow_+1',25,0,0,0,0,1,1,126,12,0);
INSERT INTO `item_weapon` VALUES (18183,'crude_arrow_+2',25,0,0,0,0,1,1,126,14,0);
INSERT INTO `item_weapon` VALUES (18184,'crude_arrow_+3',25,0,0,0,0,1,1,126,15,0);
INSERT INTO `item_weapon` VALUES (18185,'crude_arrow_+4',25,0,0,0,0,1,1,126,20,0);
INSERT INTO `item_weapon` VALUES (18186,'crude_arrow_+5',25,0,0,0,0,1,1,126,23,0);
INSERT INTO `item_weapon` VALUES (18187,'crude_arrow_+6',25,0,0,0,0,1,1,126,26,0);
INSERT INTO `item_weapon` VALUES (18188,'crude_arrow_+7',25,0,0,0,0,1,1,126,30,0);
INSERT INTO `item_weapon` VALUES (18189,'dogbolt',26,0,0,0,0,1,1,200,16,0);
INSERT INTO `item_weapon` VALUES (18190,'dogbolt_+1',26,0,0,0,0,1,1,200,18,0);
INSERT INTO `item_weapon` VALUES (18191,'dogbolt_+2',26,0,0,0,0,1,1,200,25,0);
INSERT INTO `item_weapon` VALUES (18192,'dogbolt_+3',26,0,0,0,0,1,1,200,28,0);
INSERT INTO `item_weapon` VALUES (18193,'dogbolt_+4',26,0,0,0,0,1,1,200,36,0);
INSERT INTO `item_weapon` VALUES (18194,'dogbolt_+5',26,0,0,0,0,1,1,200,45,0);
INSERT INTO `item_weapon` VALUES (18195,'antique_bullet',26,1,0,0,0,1,1,249,42,0);
INSERT INTO `item_weapon` VALUES (18196,'snr.msk._axe',6,0,0,0,0,2,1,504,88,0);
INSERT INTO `item_weapon` VALUES (18197,'bhuj_+1',6,0,0,0,0,2,1,489,90,0);
INSERT INTO `item_weapon` VALUES (18198,'byakkos_axe',6,0,0,0,0,2,1,504,94,0);
INSERT INTO `item_weapon` VALUES (18199,'ulfhedinn_axe',6,0,0,0,0,2,1,504,91,0);
INSERT INTO `item_weapon` VALUES (18200,'hydro_axe',6,0,0,0,0,2,1,504,30,0);
INSERT INTO `item_weapon` VALUES (18201,'hydro_axe_+1',6,0,0,0,0,2,1,489,31,0);
INSERT INTO `item_weapon` VALUES (18202,'hydro_cutter',6,0,0,0,0,2,1,504,52,0);
INSERT INTO `item_weapon` VALUES (18203,'hydro_cutter_+1',6,0,0,0,0,2,1,489,53,0);
INSERT INTO `item_weapon` VALUES (18204,'hydro_chopper',6,0,0,0,0,2,1,529,85,0);
INSERT INTO `item_weapon` VALUES (18205,'hydro_chopper_+1',6,0,0,0,0,2,1,514,86,0);
INSERT INTO `item_weapon` VALUES (18206,'rune_chopper',6,0,0,0,0,2,1,504,88,0);
INSERT INTO `item_weapon` VALUES (18207,'kheten',6,0,0,0,0,2,1,504,63,0);
INSERT INTO `item_weapon` VALUES (18208,'kheten_+1',6,0,0,0,0,2,1,489,64,0);
INSERT INTO `item_weapon` VALUES (18209,'platoon_cutter',6,0,0,0,0,2,1,504,32,0);
INSERT INTO `item_weapon` VALUES (18210,'raifu',6,0,0,0,0,2,1,504,63,0);
INSERT INTO `item_weapon` VALUES (18211,'gawains_axe',6,0,0,0,0,2,1,504,90,0);
INSERT INTO `item_weapon` VALUES (18212,'military_axe',6,0,0,0,0,2,1,474,46,0);
INSERT INTO `item_weapon` VALUES (18213,'mighty_axe',6,0,0,0,0,2,1,504,88,0);
INSERT INTO `item_weapon` VALUES (18214,'voulge',6,0,0,0,0,2,1,504,50,0);
INSERT INTO `item_weapon` VALUES (18215,'voulge_+1',6,0,0,0,0,2,1,489,51,0);
INSERT INTO `item_weapon` VALUES (18216,'twicer',6,0,0,0,0,2,1,504,50,0);
INSERT INTO `item_weapon` VALUES (18217,'rampager',6,0,0,0,0,2,1,504,74,500);
INSERT INTO `item_weapon` VALUES (18218,'leucous_voulge',6,0,0,0,0,2,1,504,79,0);
INSERT INTO `item_weapon` VALUES (18219,'lcs._voulge_+1',6,0,0,0,0,2,1,489,80,0);
INSERT INTO `item_weapon` VALUES (18220,'prominence_axe',6,0,0,0,0,2,1,504,23,0);
INSERT INTO `item_weapon` VALUES (18221,'martial_bhuj',6,0,0,0,0,2,1,504,88,0);
INSERT INTO `item_weapon` VALUES (18222,'fortitude_axe',6,0,0,0,0,2,1,504,64,0);
INSERT INTO `item_weapon` VALUES (18223,'toporok',6,0,0,0,0,2,1,504,92,0);
INSERT INTO `item_weapon` VALUES (18224,'toporok_+1',6,0,0,0,0,2,1,489,93,0);
INSERT INTO `item_weapon` VALUES (18225,'blizzard_toporok',6,0,0,0,0,2,1,504,92,0);
INSERT INTO `item_weapon` VALUES (18226,'darksteel_voulge',6,0,0,0,0,2,1,529,81,0);
INSERT INTO `item_weapon` VALUES (18227,'dst._voulge_+1',6,0,0,0,0,2,1,514,82,0);
INSERT INTO `item_weapon` VALUES (18228,'battery',0,0,0,0,0,25,1,1,25,0);
INSERT INTO `item_weapon` VALUES (18229,'kilo_battery',0,0,0,0,0,50,1,1,50,0);
INSERT INTO `item_weapon` VALUES (18230,'mega_battery',0,0,0,0,0,75,1,1,75,0);
INSERT INTO `item_weapon` VALUES (18231,'death_chakram',27,0,0,0,0,1,1,294,28,0);
INSERT INTO `item_weapon` VALUES (18232,'hydro_pump',0,0,0,0,0,25,1,2,25,0);
INSERT INTO `item_weapon` VALUES (18233,'kilo_pump',0,0,0,0,0,50,1,2,50,0);
INSERT INTO `item_weapon` VALUES (18234,'mega_pump',0,0,0,0,0,75,1,2,75,0);
INSERT INTO `item_weapon` VALUES (18235,'corsair_bullet',26,1,0,0,0,1,1,240,57,0);
INSERT INTO `item_weapon` VALUES (18236,'wind_fan',0,0,0,0,0,25,1,3,25,0);
INSERT INTO `item_weapon` VALUES (18237,'kilo_fan',0,0,0,0,0,50,1,3,50,0);
INSERT INTO `item_weapon` VALUES (18238,'mega_fan',0,0,0,0,0,75,1,3,75,0);
INSERT INTO `item_weapon` VALUES (18239,'healing_feather',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18240,'spirit_lantern',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18241,'refresh_musk',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18242,'wyvern_feed',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18243,'astral_pot',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18244,'virtue_stone',0,0,0,0,0,1,1,4,1,0);
INSERT INTO `item_weapon` VALUES (18245,'aureole',27,0,0,0,0,1,1,192,28,0);
INSERT INTO `item_weapon` VALUES (18246,'rogetsurin',27,0,0,0,0,1,1,286,9,0);
INSERT INTO `item_weapon` VALUES (18247,'balm_sachet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18248,'mille._sachet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18249,'olibanum_sachet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18250,'attar_sachet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18251,'sweet_sachet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18252,'civet_sachet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18253,'musk_sachet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18254,'tiphia_sting',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18255,'heavy_shell',26,2,0,0,0,1,1,360,99,0);
INSERT INTO `item_weapon` VALUES (18256,'orphic_egg',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18257,'bibiki_seashell',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18258,'thr._tomahawk',0,0,0,0,0,0,1,3,0,0);
INSERT INTO `item_weapon` VALUES (18259,'angon',0,0,0,0,0,0,1,3,0,0);
INSERT INTO `item_weapon` VALUES (18260,'relic_knuckles',1,0,0,0,0,4,1,1479,1,0);
INSERT INTO `item_weapon` VALUES (18261,'militant_knuckles',1,0,0,0,0,4,1,576,1,0);
INSERT INTO `item_weapon` VALUES (18262,'dynamis_knuckles',1,0,0,0,0,4,1,576,16,0);
INSERT INTO `item_weapon` VALUES (18263,'caestus',1,0,0,0,0,4,1,576,23,0);
INSERT INTO `item_weapon` VALUES (18264,'spharai',1,0,0,0,0,4,1,566,23,0);
INSERT INTO `item_weapon` VALUES (18265,'spharai',1,0,0,0,0,4,1,566,34,0);
INSERT INTO `item_weapon` VALUES (18266,'relic_dagger',2,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18267,'malefic_dagger',2,0,0,0,0,1,1,200,1,0);
INSERT INTO `item_weapon` VALUES (18268,'dynamis_dagger',2,0,0,0,0,1,1,200,23,0);
INSERT INTO `item_weapon` VALUES (18269,'batardeau',2,0,0,0,0,1,1,200,39,0);
INSERT INTO `item_weapon` VALUES (18270,'mandau',2,0,0,0,0,1,1,176,39,0);
INSERT INTO `item_weapon` VALUES (18271,'mandau',2,0,0,0,0,1,1,176,43,0);
INSERT INTO `item_weapon` VALUES (18272,'relic_sword',3,0,0,0,0,2,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18273,'glyptic_sword',3,0,0,0,0,2,1,240,1,0);
INSERT INTO `item_weapon` VALUES (18274,'dynamis_sword',3,0,0,0,0,2,1,240,40,0);
INSERT INTO `item_weapon` VALUES (18275,'caliburn',3,0,0,0,0,2,1,240,49,0);
INSERT INTO `item_weapon` VALUES (18276,'excalibur',3,0,0,0,0,2,1,233,49,0);
INSERT INTO `item_weapon` VALUES (18277,'excalibur',3,0,0,0,0,2,1,233,53,0);
INSERT INTO `item_weapon` VALUES (18278,'relic_blade',4,0,0,0,0,2,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18279,'gilded_blade',4,0,0,0,0,2,1,444,1,0);
INSERT INTO `item_weapon` VALUES (18280,'dynamis_blade',4,0,0,0,0,2,1,444,80,0);
INSERT INTO `item_weapon` VALUES (18281,'valhalla',4,0,0,0,0,2,1,444,86,0);
INSERT INTO `item_weapon` VALUES (18282,'ragnarok',4,0,0,0,0,2,1,431,86,0);
INSERT INTO `item_weapon` VALUES (18283,'ragnarok',4,0,0,0,0,2,1,431,99,0);
INSERT INTO `item_weapon` VALUES (18284,'relic_axe',5,0,0,0,0,2,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18285,'leonine_axe',5,0,0,0,0,2,1,288,1,0);
INSERT INTO `item_weapon` VALUES (18286,'dynamis_axe',5,0,0,0,0,2,1,288,46,0);
INSERT INTO `item_weapon` VALUES (18287,'ogre_killer',5,0,0,0,0,2,1,288,53,0);
INSERT INTO `item_weapon` VALUES (18288,'guttler',5,0,0,0,0,2,1,280,53,0);
INSERT INTO `item_weapon` VALUES (18289,'guttler',5,0,0,0,0,2,1,280,62,0);
INSERT INTO `item_weapon` VALUES (18290,'relic_bhuj',6,0,0,0,0,2,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18291,'agonal_bhuj',6,0,0,0,0,2,1,504,1,0);
INSERT INTO `item_weapon` VALUES (18292,'dynamis_bhuj',6,0,0,0,0,2,1,504,89,0);
INSERT INTO `item_weapon` VALUES (18293,'abaddon_killer',6,0,0,0,0,2,1,504,99,0);
INSERT INTO `item_weapon` VALUES (18294,'bravura',6,0,0,0,0,2,1,488,99,0);
INSERT INTO `item_weapon` VALUES (18295,'bravura',6,0,0,0,0,2,1,488,111,0);
INSERT INTO `item_weapon` VALUES (18296,'relic_lance',8,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18297,'hotspur_lance',8,0,0,0,0,1,1,507,1,0);
INSERT INTO `item_weapon` VALUES (18298,'dynamis_lance',8,0,0,0,0,1,1,507,82,0);
INSERT INTO `item_weapon` VALUES (18299,'gae_assail',8,0,0,0,0,1,1,507,100,0);
INSERT INTO `item_weapon` VALUES (18300,'gungnir',8,0,0,0,0,1,1,492,100,0);
INSERT INTO `item_weapon` VALUES (18301,'gungnir',8,0,0,0,0,1,1,492,112,0);
INSERT INTO `item_weapon` VALUES (18302,'relic_scythe',7,0,0,0,0,2,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18303,'memento_scythe',7,0,0,0,0,2,1,528,1,0);
INSERT INTO `item_weapon` VALUES (18304,'dynamis_scythe',7,0,0,0,0,2,1,528,82,0);
INSERT INTO `item_weapon` VALUES (18305,'bec_de_faucon',7,0,0,0,0,2,1,528,103,0);
INSERT INTO `item_weapon` VALUES (18306,'apocalypse',7,0,0,0,0,2,1,513,103,0);
INSERT INTO `item_weapon` VALUES (18307,'apocalypse',7,0,0,0,0,2,1,513,117,0);
INSERT INTO `item_weapon` VALUES (18308,'ihintanto',9,0,0,0,0,2,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18309,'mimizuku',9,0,0,0,0,2,1,227,1,0);
INSERT INTO `item_weapon` VALUES (18310,'rogetsu',9,0,0,0,0,2,1,227,33,0);
INSERT INTO `item_weapon` VALUES (18311,'yoshimitsu',9,0,0,0,0,2,1,227,42,0);
INSERT INTO `item_weapon` VALUES (18312,'kikoku',9,0,0,0,0,2,1,210,42,0);
INSERT INTO `item_weapon` VALUES (18313,'kikoku',9,0,0,0,0,2,1,210,48,0);
INSERT INTO `item_weapon` VALUES (18314,'ito',10,0,0,0,0,2,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18315,'hayatemaru',10,0,0,0,0,2,1,450,1,0);
INSERT INTO `item_weapon` VALUES (18316,'oboromaru',10,0,0,0,0,2,1,450,76,0);
INSERT INTO `item_weapon` VALUES (18317,'totsukanotsurugi',10,0,0,0,0,2,1,450,88,0);
INSERT INTO `item_weapon` VALUES (18318,'amanomurakumo',10,0,0,0,0,2,1,437,88,0);
INSERT INTO `item_weapon` VALUES (18319,'amanomurakumo',10,0,0,0,0,2,1,437,98,0);
INSERT INTO `item_weapon` VALUES (18320,'relic_maul',11,0,0,0,0,3,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18321,'battering_maul',11,0,0,0,0,3,1,340,1,0);
INSERT INTO `item_weapon` VALUES (18322,'dynamis_maul',11,0,0,0,0,3,1,340,30,0);
INSERT INTO `item_weapon` VALUES (18323,'gullintani',11,0,0,0,0,3,1,340,57,0);
INSERT INTO `item_weapon` VALUES (18324,'mjollnir',11,0,0,0,0,3,1,308,57,0);
INSERT INTO `item_weapon` VALUES (18325,'mjollnir',11,0,0,0,0,3,1,308,69,0);
INSERT INTO `item_weapon` VALUES (18326,'relic_staff',12,0,0,0,0,3,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18327,'sages_staff',12,0,0,0,0,3,1,402,1,0);
INSERT INTO `item_weapon` VALUES (18328,'dynamis_staff',12,0,0,0,0,3,1,402,55,0);
INSERT INTO `item_weapon` VALUES (18329,'thyrus',12,0,0,0,0,3,1,402,72,0);
INSERT INTO `item_weapon` VALUES (18330,'claustrum',12,0,0,0,0,3,1,390,72,0);
INSERT INTO `item_weapon` VALUES (18331,'claustrum',12,0,0,0,0,3,1,390,88,0);
INSERT INTO `item_weapon` VALUES (18332,'relic_gun',26,1,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18333,'marksman_gun',26,1,0,0,0,1,1,600,1,0);
INSERT INTO `item_weapon` VALUES (18334,'dynamis_gun',26,1,0,0,0,1,1,600,39,0);
INSERT INTO `item_weapon` VALUES (18335,'ferdinand',26,1,0,0,0,1,1,600,47,0);
INSERT INTO `item_weapon` VALUES (18336,'annihilator',26,1,0,0,0,1,1,582,47,0);
INSERT INTO `item_weapon` VALUES (18337,'annihilator',26,1,0,0,0,1,1,582,59,0);
INSERT INTO `item_weapon` VALUES (18338,'relic_horn',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (18339,'pyrrhic_horn',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (18340,'dynamis_horn',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (18341,'millennium_horn',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (18342,'gjallarhorn',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (18343,'pans_horn',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (18344,'relic_bow',25,4,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18345,'wolver_bow',25,4,0,0,0,1,1,540,1,0);
INSERT INTO `item_weapon` VALUES (18346,'dynamis_bow',25,4,0,0,0,1,1,540,68,0);
INSERT INTO `item_weapon` VALUES (18347,'futatokoroto',25,4,0,0,0,1,1,540,81,0);
INSERT INTO `item_weapon` VALUES (18348,'yoichinoyumi',25,4,0,0,0,1,1,524,81,0);
INSERT INTO `item_weapon` VALUES (18349,'yoichinoyumi',25,4,0,0,0,1,1,524,96,0);
INSERT INTO `item_weapon` VALUES (18350,'tourney_patas',1,0,0,0,0,4,1,576,11,0);
INSERT INTO `item_weapon` VALUES (18351,'meteor_cesti',1,0,0,0,0,4,1,516,8,0);
INSERT INTO `item_weapon` VALUES (18352,'mighty_patas',1,0,0,0,0,4,1,576,17,0);
INSERT INTO `item_weapon` VALUES (18353,'adargas',1,0,0,0,0,4,1,534,10,0);
INSERT INTO `item_weapon` VALUES (18354,'adargas_+1',1,0,0,0,0,4,1,529,11,0);
INSERT INTO `item_weapon` VALUES (18355,'hushed_baghnakhs',1,0,0,0,0,4,1,540,5,0);
INSERT INTO `item_weapon` VALUES (18356,'martial_knuckles',1,0,0,0,0,4,1,576,16,0);
INSERT INTO `item_weapon` VALUES (18357,'melt_claws',1,0,0,0,0,4,1,546,9,0);
INSERT INTO `item_weapon` VALUES (18358,'wagh_baghnakhs',1,0,0,0,0,4,1,540,13,0);
INSERT INTO `item_weapon` VALUES (18359,'boreas_cesti',1,0,0,0,0,4,1,528,6,0);
INSERT INTO `item_weapon` VALUES (18360,'faith_baghnakhs',1,0,0,0,0,4,1,593,9,0);
INSERT INTO `item_weapon` VALUES (18361,'ponder._manoples',1,0,0,0,0,4,1,602,20,0);
INSERT INTO `item_weapon` VALUES (18362,'sainti',1,0,0,0,0,4,1,531,10,0);
INSERT INTO `item_weapon` VALUES (18363,'sainti_+1',1,0,0,0,0,4,1,529,11,0);
INSERT INTO `item_weapon` VALUES (18364,'pahluwan_katars',1,0,0,0,0,4,1,564,16,0);
INSERT INTO `item_weapon` VALUES (18365,'pahluwan_patas',1,0,0,0,0,4,1,576,17,0);
INSERT INTO `item_weapon` VALUES (18366,'gust_claymore',4,0,0,0,0,2,1,444,22,0);
INSERT INTO `item_weapon` VALUES (18367,'gust_claymore_+1',4,0,0,0,0,2,1,431,23,0);
INSERT INTO `item_weapon` VALUES (18368,'gust_sword',4,0,0,0,0,2,1,456,55,0);
INSERT INTO `item_weapon` VALUES (18369,'gust_sword_+1',4,0,0,0,0,2,1,443,56,0);
INSERT INTO `item_weapon` VALUES (18370,'gust_tongue',4,0,0,0,0,2,1,480,80,0);
INSERT INTO `item_weapon` VALUES (18371,'gust_tongue_+1',4,0,0,0,0,2,1,466,81,0);
INSERT INTO `item_weapon` VALUES (18372,'balans_sword',4,0,0,0,0,2,1,466,83,0);
INSERT INTO `item_weapon` VALUES (18373,'balins_sword',4,0,0,0,0,2,1,480,84,0);
INSERT INTO `item_weapon` VALUES (18374,'mighty_sword',4,0,0,0,0,2,1,444,75,0);
INSERT INTO `item_weapon` VALUES (18375,'falx',4,0,0,0,0,2,1,430,42,0);
INSERT INTO `item_weapon` VALUES (18376,'falx_+1',4,0,0,0,0,2,1,421,43,0);
INSERT INTO `item_weapon` VALUES (18377,'mercurial_sword',4,0,0,0,0,2,4,444,26,0);
INSERT INTO `item_weapon` VALUES (18378,'subduer',4,0,0,0,0,2,1,444,72,500);
INSERT INTO `item_weapon` VALUES (18379,'vulcan_claymore',4,0,0,0,0,2,1,444,26,0);
INSERT INTO `item_weapon` VALUES (18380,'martial_sword',4,0,0,0,0,2,1,444,76,0);
INSERT INTO `item_weapon` VALUES (18381,'prominence_sword',4,0,0,0,0,2,1,456,40,0);
INSERT INTO `item_weapon` VALUES (18382,'darksteel_falx',4,0,0,0,0,2,1,451,72,0);
INSERT INTO `item_weapon` VALUES (18383,'darksteel_falx_+1',4,0,0,0,0,2,1,442,73,0);
INSERT INTO `item_weapon` VALUES (18384,'lucent_sword',4,0,0,0,0,2,1,456,35,0);
INSERT INTO `item_weapon` VALUES (18385,'algol',4,0,0,0,0,2,1,489,85,0);
INSERT INTO `item_weapon` VALUES (18386,'gloom_claymore',4,0,0,0,0,2,1,444,76,0);
INSERT INTO `item_weapon` VALUES (18387,'djinnbringer',4,0,0,0,0,2,1,444,81,0);
INSERT INTO `item_weapon` VALUES (18388,'doombringer',4,0,0,0,0,2,1,480,84,0);
INSERT INTO `item_weapon` VALUES (18389,'crude_sword',4,0,0,0,0,3,1,444,76,0);
INSERT INTO `item_weapon` VALUES (18390,'templar_hammer',11,0,0,0,0,3,1,310,27,0);
INSERT INTO `item_weapon` VALUES (18391,'sacred_mace',11,0,0,0,0,3,1,300,24,0);
INSERT INTO `item_weapon` VALUES (18392,'sacred_maul',11,0,0,0,0,3,1,324,26,0);
INSERT INTO `item_weapon` VALUES (18393,'sacred_wand',11,0,0,0,0,3,1,216,18,0);
INSERT INTO `item_weapon` VALUES (18394,'pilgrims_wand',11,0,0,0,0,3,1,216,6,0);
INSERT INTO `item_weapon` VALUES (18395,'seawolf_cudgel',11,0,0,0,0,3,1,340,40,0);
INSERT INTO `item_weapon` VALUES (18396,'sea_rob._cudgel',11,0,0,0,0,3,1,340,42,0);
INSERT INTO `item_weapon` VALUES (18397,'prudence_rod',11,0,0,0,0,3,1,288,22,0);
INSERT INTO `item_weapon` VALUES (18398,'raphaels_rod',11,0,0,0,0,3,1,320,40,0);
INSERT INTO `item_weapon` VALUES (18399,'charm_wand',11,0,0,0,0,3,1,264,2,0);
INSERT INTO `item_weapon` VALUES (18400,'charm_wand_+1',11,0,0,0,0,3,1,264,3,0);
INSERT INTO `item_weapon` VALUES (18401,'moogle_rod',11,0,0,0,0,3,1,288,1,0);
INSERT INTO `item_weapon` VALUES (18402,'mana_wand',11,0,0,0,0,3,1,216,5,0);
INSERT INTO `item_weapon` VALUES (18403,'high_mana_wand',11,0,0,0,0,3,1,216,10,0);
INSERT INTO `item_weapon` VALUES (18404,'ramuhs_mace',11,0,0,0,0,3,1,310,36,0);
INSERT INTO `item_weapon` VALUES (18405,'jadagna',11,0,0,0,0,3,1,340,39,0);
INSERT INTO `item_weapon` VALUES (18406,'jadagna_+1',11,0,0,0,0,3,1,334,40,0);
INSERT INTO `item_weapon` VALUES (18407,'imperial_wand',11,0,0,0,0,3,1,216,23,0);
INSERT INTO `item_weapon` VALUES (18408,'yigit_bulawa',11,0,0,0,0,3,1,310,36,0);
INSERT INTO `item_weapon` VALUES (18409,'jadagna_-1',11,0,0,0,0,3,1,340,10,0);
INSERT INTO `item_weapon` VALUES (18410,'melt_katana',9,0,0,0,0,2,1,232,25,0);
INSERT INTO `item_weapon` VALUES (18411,'buboso',9,0,0,0,0,2,1,190,25,0);
INSERT INTO `item_weapon` VALUES (18412,'gassan',9,0,0,0,0,2,1,227,12,0);
INSERT INTO `item_weapon` VALUES (18413,'hirenjaku',9,0,0,0,0,2,1,227,37,0);
INSERT INTO `item_weapon` VALUES (18414,'hirenjaku_+1',9,0,0,0,0,2,1,222,38,0);
INSERT INTO `item_weapon` VALUES (18415,'tojaku',9,0,0,0,0,2,1,227,37,0);
INSERT INTO `item_weapon` VALUES (18416,'karasuageha',9,0,0,0,0,2,1,190,29,0);
INSERT INTO `item_weapon` VALUES (18417,'sayosamonji',9,0,0,0,0,2,1,227,37,0);
INSERT INTO `item_weapon` VALUES (18418,'otori',9,0,0,0,0,2,1,242,39,0);
INSERT INTO `item_weapon` VALUES (18419,'kugui',9,0,0,0,0,2,1,242,39,0);
INSERT INTO `item_weapon` VALUES (18420,'hayabusa',9,0,0,0,0,2,1,190,28,0);
INSERT INTO `item_weapon` VALUES (18421,'hayabusa_+1',9,0,0,0,0,2,1,185,29,0);
INSERT INTO `item_weapon` VALUES (18422,'ryumon',9,0,0,0,0,2,1,227,38,0);
INSERT INTO `item_weapon` VALUES (18423,'izayoi',9,0,0,0,0,2,1,232,37,0);
INSERT INTO `item_weapon` VALUES (18424,'izayoi_+1',9,0,0,0,0,2,1,227,38,0);
INSERT INTO `item_weapon` VALUES (18425,'perdu_blade',9,0,0,0,0,2,1,190,27,0);
INSERT INTO `item_weapon` VALUES (18426,'sasuke_katana',9,0,0,0,0,2,1,227,33,250);
INSERT INTO `item_weapon` VALUES (18427,'hanafubuki',9,0,0,0,0,2,1,227,24,0);
INSERT INTO `item_weapon` VALUES (18428,'kogitsunemaru',9,0,0,0,0,2,1,227,34,0);
INSERT INTO `item_weapon` VALUES (18429,'shusui',9,0,0,0,0,2,1,227,37,0);
INSERT INTO `item_weapon` VALUES (18430,'oninohocho',9,0,0,0,0,2,1,227,30,0);
INSERT INTO `item_weapon` VALUES (18431,'butachi',10,0,0,0,0,2,1,450,80,0);
INSERT INTO `item_weapon` VALUES (18432,'butachi_+1',10,0,0,0,0,2,1,437,81,0);
INSERT INTO `item_weapon` VALUES (18433,'kagiroi',10,0,0,0,0,2,1,450,80,0);
INSERT INTO `item_weapon` VALUES (18434,'kosetsusamonji',10,0,0,0,0,2,1,420,76,0);
INSERT INTO `item_weapon` VALUES (18435,'hotarumaru',10,0,0,0,0,2,1,420,78,0);
INSERT INTO `item_weapon` VALUES (18436,'lotus_katana',10,0,0,0,0,2,1,280,1,0);
INSERT INTO `item_weapon` VALUES (18437,'namikirimaru',10,0,0,0,0,2,1,420,60,0);
INSERT INTO `item_weapon` VALUES (18438,'kumokirimaru',10,0,0,0,0,2,1,450,80,0);
INSERT INTO `item_weapon` VALUES (18439,'shirogatana',10,0,0,0,0,2,1,420,72,0);
INSERT INTO `item_weapon` VALUES (18440,'shirogatana_+1',10,0,0,0,0,2,1,407,73,0);
INSERT INTO `item_weapon` VALUES (18441,'shinai',10,0,0,0,0,2,1,480,2,0);
INSERT INTO `item_weapon` VALUES (18442,'taimakuniyuki_+1',10,0,0,0,0,2,1,407,90,0);
INSERT INTO `item_weapon` VALUES (18443,'windslicer',10,0,0,0,0,2,1,450,76,250);
INSERT INTO `item_weapon` VALUES (18444,'tsurugitachi',10,0,0,0,0,2,1,428,51,0);
INSERT INTO `item_weapon` VALUES (18445,'amakura',10,0,0,0,0,2,1,450,71,0);
INSERT INTO `item_weapon` VALUES (18446,'pachipachio',10,0,0,0,0,2,1,480,82,0);
INSERT INTO `item_weapon` VALUES (18447,'nanatsusaya',10,0,0,0,0,2,1,420,77,0);
INSERT INTO `item_weapon` VALUES (18448,'hacchonenbutsu',10,0,0,0,0,2,1,378,70,0);
INSERT INTO `item_weapon` VALUES (18449,'namioyogi',10,0,0,0,0,2,1,450,80,0);
INSERT INTO `item_weapon` VALUES (18450,'mukademaru',10,0,0,0,0,2,1,420,74,0);
INSERT INTO `item_weapon` VALUES (18451,'mokusa',10,0,0,0,0,2,1,420,39,0);
INSERT INTO `item_weapon` VALUES (18452,'rindomaru',10,0,0,0,0,2,1,450,77,0);
INSERT INTO `item_weapon` VALUES (18453,'unshomaru',10,0,0,0,0,2,1,450,81,0);
INSERT INTO `item_weapon` VALUES (18454,'ishikirimaru',10,0,0,0,0,2,1,480,100,0);
INSERT INTO `item_weapon` VALUES (18455,'ame-no-ohabari',10,0,0,0,0,2,1,437,99,0);
INSERT INTO `item_weapon` VALUES (18456,'yoshihiro',10,0,0,0,0,2,1,450,76,0);
INSERT INTO `item_weapon` VALUES (18457,'murasamemaru',10,0,0,0,0,2,1,407,111,0);
INSERT INTO `item_weapon` VALUES (18458,'bizen-osafune',10,0,0,0,0,2,1,420,110,0);
INSERT INTO `item_weapon` VALUES (18459,'heshikiri-hasebe',10,0,0,0,0,2,1,450,117,0);
INSERT INTO `item_weapon` VALUES (18460,'kagotsurube',10,0,0,0,0,2,1,464,118,0);
INSERT INTO `item_weapon` VALUES (18461,'nikko-ichimonji',10,0,0,0,0,2,1,450,115,0);
INSERT INTO `item_weapon` VALUES (18462,'sasanuki',10,0,0,0,0,2,1,420,95,0);
INSERT INTO `item_weapon` VALUES (18463,'sasanuki_+1',10,0,0,0,0,2,1,407,96,0);
INSERT INTO `item_weapon` VALUES (18464,'ark_tachi',10,0,0,0,0,2,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18465,'genjito',10,0,0,0,0,2,1,450,105,0);
INSERT INTO `item_weapon` VALUES (18466,'tenkomaru',10,0,0,0,0,2,1,437,108,0);
INSERT INTO `item_weapon` VALUES (18468,'bonanza_ball',27,0,0,0,0,1,1,168,1,0);
INSERT INTO `item_weapon` VALUES (18469,'moogle_moolah',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18470,'cheruski_needle',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18471,'brigantia_pebble',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18472,'psilomene',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18473,'flame_sachet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18474,'snow_sachet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18475,'breeze_sachet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18476,'soil_sachet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18477,'thunder_sachet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18478,'aqua_sachet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18479,'light_sachet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18480,'shadow_sachet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18481,'lucent_axe',6,0,0,0,0,2,1,504,52,0);
INSERT INTO `item_weapon` VALUES (18482,'amood',6,0,0,0,0,2,1,504,88,0);
INSERT INTO `item_weapon` VALUES (18483,'amood_+1',6,0,0,0,0,2,1,489,89,0);
INSERT INTO `item_weapon` VALUES (18484,'wamoura_axe',6,0,0,0,0,2,1,504,88,0);
INSERT INTO `item_weapon` VALUES (18485,'imperial_bhuj',6,0,0,0,0,2,1,504,93,0);
INSERT INTO `item_weapon` VALUES (18486,'wardancer',6,0,0,0,0,2,1,504,89,0);
INSERT INTO `item_weapon` VALUES (18487,'eriks_axe',6,0,0,0,0,2,1,504,88,0);
INSERT INTO `item_weapon` VALUES (18488,'assailants_axe',6,0,0,0,0,2,1,504,19,0);
INSERT INTO `item_weapon` VALUES (18489,'dark_amood',6,0,0,0,0,2,1,504,85,0);
INSERT INTO `item_weapon` VALUES (18490,'dark_amood_+1',6,0,0,0,0,2,1,489,86,0);
INSERT INTO `item_weapon` VALUES (18491,'perdu_voulge',6,0,0,0,0,2,1,504,91,0);
INSERT INTO `item_weapon` VALUES (18492,'sturdy_axe',6,0,0,0,0,2,1,504,87,250);
INSERT INTO `item_weapon` VALUES (18493,'regiment_kheten',6,0,0,0,0,2,1,504,63,0);
INSERT INTO `item_weapon` VALUES (18494,'fourth_toporok',6,0,0,0,0,2,1,474,88,0);
INSERT INTO `item_weapon` VALUES (18495,'wootz_amood',6,0,0,0,0,2,1,504,90,0);
INSERT INTO `item_weapon` VALUES (18496,'wootz_amood_+1',6,0,0,0,0,2,1,489,91,0);
INSERT INTO `item_weapon` VALUES (18497,'foolkiller',6,0,0,0,0,2,1,489,90,0);
INSERT INTO `item_weapon` VALUES (18498,'balestarius',6,0,0,0,0,2,1,504,88,0);
INSERT INTO `item_weapon` VALUES (18499,'alastor',6,0,0,0,0,2,1,504,88,0);
INSERT INTO `item_weapon` VALUES (18500,'sparth',6,0,0,0,0,2,1,504,89,0);
INSERT INTO `item_weapon` VALUES (18501,'seismic_axe',6,0,0,0,0,2,1,504,92,0);
INSERT INTO `item_weapon` VALUES (18502,'trainee_axe',6,0,0,0,0,2,1,504,1,0);
INSERT INTO `item_weapon` VALUES (18503,'mammut',6,0,0,0,0,2,1,504,40,0);
INSERT INTO `item_weapon` VALUES (18504,'eventreuse',6,0,0,0,0,2,1,504,90,0);
INSERT INTO `item_weapon` VALUES (18505,'erlkings_kheten',6,0,0,0,0,2,1,504,91,0);
INSERT INTO `item_weapon` VALUES (18506,'tewhatewha',6,0,0,0,0,2,1,529,69,0);
INSERT INTO `item_weapon` VALUES (18507,'kinship_axe',6,0,0,0,0,2,3,504,30,0);
INSERT INTO `item_weapon` VALUES (18508,'lyft_voulge',6,0,0,0,0,2,1,514,96,0);
INSERT INTO `item_weapon` VALUES (18509,'tewhatewha+1',6,0,0,0,0,2,1,514,70,0);
INSERT INTO `item_weapon` VALUES (18510,'vermeil_bhuj',6,0,0,0,0,2,1,504,104,0);
INSERT INTO `item_weapon` VALUES (18511,'dolor_bhuj',6,0,0,0,0,2,1,504,96,0);
INSERT INTO `item_weapon` VALUES (18512,'dolor_bhuj_+1',6,0,0,0,0,2,1,489,97,0);
INSERT INTO `item_weapon` VALUES (18513,'barbarus_bhuj',6,0,0,0,0,2,1,488,112,0);
INSERT INTO `item_weapon` VALUES (18514,'magnus_toporok',6,0,0,0,0,2,1,504,87,0);
INSERT INTO `item_weapon` VALUES (18515,'widowmaker',6,0,0,0,0,2,1,504,124,0);
INSERT INTO `item_weapon` VALUES (18516,'warlords_axe',6,0,0,0,0,2,1,488,118,0);
INSERT INTO `item_weapon` VALUES (18517,'elephas_axe',6,0,0,0,0,2,1,504,109,0);
INSERT INTO `item_weapon` VALUES (18518,'elephas_axe_+1',6,0,0,0,0,2,1,489,110,0);
INSERT INTO `item_weapon` VALUES (18519,'oneiros_axe',6,0,0,0,0,2,1,589,140,0);
INSERT INTO `item_weapon` VALUES (18520,'laceratrice',6,0,0,0,0,2,1,504,128,0);
INSERT INTO `item_weapon` VALUES (18521,'dies_irae',6,0,0,0,0,2,1,489,137,0);
INSERT INTO `item_weapon` VALUES (18522,'firnaxe',6,0,0,0,0,2,1,504,118,0);
INSERT INTO `item_weapon` VALUES (18523,'firnaxe_+1',6,0,0,0,0,2,1,489,119,0);
INSERT INTO `item_weapon` VALUES (18524,'huskarl_axe',6,0,0,0,0,2,1,504,132,0);
INSERT INTO `item_weapon` VALUES (18525,'himthige',6,0,0,0,0,2,1,489,140,0);
INSERT INTO `item_weapon` VALUES (18531,'veldt_axe_+1',5,0,0,0,0,2,1,268,28,0);
INSERT INTO `item_weapon` VALUES (18532,'cleofun_axe',5,0,0,0,0,2,1,280,63,0);
INSERT INTO `item_weapon` VALUES (18533,'magnus_axe',5,0,0,0,0,2,1,276,46,0);
INSERT INTO `item_weapon` VALUES (18534,'charmers_merlin',5,0,0,0,0,2,1,288,68,0);
INSERT INTO `item_weapon` VALUES (18535,'carabiniers_axe',5,0,0,0,0,2,1,276,49,0);
INSERT INTO `item_weapon` VALUES (18536,'artios_axe',5,0,0,0,0,2,1,280,64,0);
INSERT INTO `item_weapon` VALUES (18537,'maiden_tabar',5,0,0,0,0,2,1,288,61,0);
INSERT INTO `item_weapon` VALUES (18538,'maiden_tabar_+1',5,0,0,0,0,2,1,280,62,0);
INSERT INTO `item_weapon` VALUES (18539,'tonatiuh_axe',5,0,0,0,0,2,1,296,69,0);
INSERT INTO `item_weapon` VALUES (18540,'barbican_axe',5,0,0,0,0,2,1,278,63,0);
INSERT INTO `item_weapon` VALUES (18541,'tjukurrpa_axe',5,0,0,0,0,2,1,288,70,0);
INSERT INTO `item_weapon` VALUES (18542,'aytanri',5,0,0,0,0,2,1,288,78,0);
INSERT INTO `item_weapon` VALUES (18543,'breidox',5,0,0,0,0,2,1,288,73,0);
INSERT INTO `item_weapon` VALUES (18544,'breidox_+1',5,0,0,0,0,2,1,280,74,0);
INSERT INTO `item_weapon` VALUES (18545,'ark_tabar',5,0,0,0,0,2,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18546,'gibbous_axe',5,0,0,0,0,2,1,296,76,0);
INSERT INTO `item_weapon` VALUES (18547,'ravanas_axe',5,0,0,0,0,2,1,276,75,0);
INSERT INTO `item_weapon` VALUES (18551,'twilight_scythe',7,0,0,0,0,2,1,513,128,0);
INSERT INTO `item_weapon` VALUES (18552,'maleficus',7,0,0,0,0,2,1,501,98,0);
INSERT INTO `item_weapon` VALUES (18553,'woeborn',7,0,0,0,0,2,1,528,131,0);
INSERT INTO `item_weapon` VALUES (18554,'darklinn_scythe',7,0,0,0,0,2,1,513,123,0);
INSERT INTO `item_weapon` VALUES (18555,'sectum_sickle',7,0,0,0,0,2,1,501,109,0);
INSERT INTO `item_weapon` VALUES (18556,'sectum_sickle+1',7,0,0,0,0,2,1,490,110,0);
INSERT INTO `item_weapon` VALUES (18557,'sortilege_scythe',7,0,0,0,0,2,1,528,137,0);
INSERT INTO `item_weapon` VALUES (18558,'wroth_scythe',7,0,0,0,0,2,1,528,147,0);
INSERT INTO `item_weapon` VALUES (18559,'void_scythe',7,0,0,0,0,2,1,513,145,0);
INSERT INTO `item_weapon` VALUES (18560,'nirastamo',7,0,0,0,0,2,1,528,140,0);
INSERT INTO `item_weapon` VALUES (18561,'yhatdhara',7,0,0,0,0,2,1,480,119,0);
INSERT INTO `item_weapon` VALUES (18562,'yhatdhara_+1',7,0,0,0,0,2,1,466,120,0);
INSERT INTO `item_weapon` VALUES (18563,'ark_scythe',7,0,0,0,0,2,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18564,'devilish_scythe',7,0,0,0,0,2,1,528,130,0);
INSERT INTO `item_weapon` VALUES (18565,'adflictio',7,0,0,0,0,2,1,513,134,0);
INSERT INTO `item_weapon` VALUES (18566,'crepuscular_scythe',7,0,0,0,0,2,1,513,360,0); -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (18567,'colibri_scythe',7,0,0,0,0,2,1,528,1,0);       -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (18571,'daurdabla',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (18572,'gjallarhorn',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (18573,'pyf_harp',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (18574,'daurdabla',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (18575,'daurdabla',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (18576,'daurdabla',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (18577,'gjallarhorn',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (18578,'gjallarhorn',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (18579,'gjallarhorn',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (18580,'gjallarhorn',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (18581,'carbuncles_pole',12,0,0,0,0,3,1,402,55,0);
INSERT INTO `item_weapon` VALUES (18582,'yigit_staff',12,0,0,0,0,3,1,360,56,0);
INSERT INTO `item_weapon` VALUES (18583,'imperial_pole',12,0,0,0,0,3,1,402,60,0);
INSERT INTO `item_weapon` VALUES (18584,'astral_staff',12,0,0,0,0,3,1,366,40,0);
INSERT INTO `item_weapon` VALUES (18585,'kinnara_pole',12,0,0,0,0,3,1,366,30,0);
INSERT INTO `item_weapon` VALUES (18586,'flexible_pole',12,0,0,0,0,3,1,402,20,0);
INSERT INTO `item_weapon` VALUES (18587,'dryad_staff',12,0,0,0,0,3,1,366,29,0);
INSERT INTO `item_weapon` VALUES (18588,'perdu_staff',12,0,0,0,0,3,1,399,60,0);
INSERT INTO `item_weapon` VALUES (18589,'mages_staff',12,0,0,0,0,3,1,402,55,250);
INSERT INTO `item_weapon` VALUES (18590,'scepter_staff',12,0,0,0,0,3,1,402,55,250);
INSERT INTO `item_weapon` VALUES (18591,'pastoral_staff',12,0,0,0,0,3,1,402,40,0);
INSERT INTO `item_weapon` VALUES (18592,'elder_staff',12,0,0,0,0,3,1,402,55,250);
INSERT INTO `item_weapon` VALUES (18593,'alkalurops',12,0,0,0,0,3,1,366,49,0);
INSERT INTO `item_weapon` VALUES (18594,'dorje',12,0,0,0,0,3,1,402,42,0);
INSERT INTO `item_weapon` VALUES (18595,'mekki_shakki',12,0,0,0,0,3,1,412,70,0);
INSERT INTO `item_weapon` VALUES (18596,'kebbie',12,0,0,0,0,3,1,366,56,0);
INSERT INTO `item_weapon` VALUES (18597,'catalyst',12,0,0,0,0,3,1,402,60,0);
INSERT INTO `item_weapon` VALUES (18598,'prester',12,0,0,0,0,3,1,366,58,0);
INSERT INTO `item_weapon` VALUES (18599,'pestle',12,0,0,0,0,3,1,366,11,0);
INSERT INTO `item_weapon` VALUES (18600,'cavers_shovel',12,0,0,0,0,3,1,402,1,0);
INSERT INTO `item_weapon` VALUES (18601,'fay_crozier',12,0,0,0,0,3,1,366,50,0);
INSERT INTO `item_weapon` VALUES (18602,'fay_staff',12,0,0,0,0,3,1,402,54,0);
INSERT INTO `item_weapon` VALUES (18603,'majestas',12,0,0,0,0,3,1,412,42,0);
INSERT INTO `item_weapon` VALUES (18604,'astaroth_cane',12,0,0,0,0,3,1,366,14,0);
INSERT INTO `item_weapon` VALUES (18605,'melampus_staff',12,0,0,0,0,3,1,366,16,0);
INSERT INTO `item_weapon` VALUES (18606,'passaddhi_staff',12,0,0,0,0,3,1,366,15,0);
INSERT INTO `item_weapon` VALUES (18607,'ceres_spica',12,0,0,0,0,3,1,366,20,0);
INSERT INTO `item_weapon` VALUES (18608,'atesh_pole',12,0,0,0,0,3,1,402,35,0);
INSERT INTO `item_weapon` VALUES (18609,'lyft_pole',12,0,0,0,0,3,1,412,69,0);
INSERT INTO `item_weapon` VALUES (18610,'spiro_staff',12,0,0,0,0,3,1,366,9,0);
INSERT INTO `item_weapon` VALUES (18611,'qi_staff',12,0,0,0,0,3,1,412,16,0);
INSERT INTO `item_weapon` VALUES (18612,'ram_staff',12,0,0,0,0,3,1,366,1,0);
INSERT INTO `item_weapon` VALUES (18613,'fourth_staff',12,0,0,0,0,3,1,366,1,0);
INSERT INTO `item_weapon` VALUES (18614,'cobra_staff',12,0,0,0,0,3,1,366,1,0);
INSERT INTO `item_weapon` VALUES (18615,'passaddhi_staff_+1',12,0,0,0,0,3,1,356,16,0);
INSERT INTO `item_weapon` VALUES (18616,'qi_staff_+1',12,0,0,0,0,3,1,399,17,0);
INSERT INTO `item_weapon` VALUES (18617,'cracked_staff',12,0,0,0,0,3,1,366,1,0);
INSERT INTO `item_weapon` VALUES (18618,'samudra',12,0,0,0,0,3,1,360,55,0);
INSERT INTO `item_weapon` VALUES (18619,'chthonic_staff',12,0,0,0,0,3,1,390,83,0);
INSERT INTO `item_weapon` VALUES (18620,'magnus_pole',12,0,0,0,0,3,1,402,64,0);
INSERT INTO `item_weapon` VALUES (18621,'warmages_pole',12,0,0,0,0,3,1,402,77,0);
INSERT INTO `item_weapon` VALUES (18622,'warmages_pole_+1',12,0,0,0,0,3,1,390,78,0);
INSERT INTO `item_weapon` VALUES (18623,'chtonic_staff',12,0,0,0,0,3,1,356,45,0);
INSERT INTO `item_weapon` VALUES (18624,'numen_staff',12,0,0,0,0,3,1,366,51,0);
INSERT INTO `item_weapon` VALUES (18625,'gerras_staff',12,0,0,0,0,3,1,366,75,0);
INSERT INTO `item_weapon` VALUES (18626,'plenitas_virga',12,0,0,0,0,3,1,360,98,0);
INSERT INTO `item_weapon` VALUES (18627,'bryojas_staff',12,0,0,0,0,3,1,412,80,0);
INSERT INTO `item_weapon` VALUES (18628,'flete_pole',12,0,0,0,0,3,1,402,80,0);
INSERT INTO `item_weapon` VALUES (18629,'flete_pole_+1',12,0,0,0,0,3,1,390,81,0);
INSERT INTO `item_weapon` VALUES (18630,'nathushne',12,0,0,0,0,3,1,366,60,0);
INSERT INTO `item_weapon` VALUES (18631,'nathushne_+1',12,0,0,0,0,3,1,356,61,0);
INSERT INTO `item_weapon` VALUES (18632,'iridal_staff',12,0,0,0,0,3,1,366,30,0);
INSERT INTO `item_weapon` VALUES (18633,'chatoyant_staff',12,0,0,0,0,3,1,356,35,0);
INSERT INTO `item_weapon` VALUES (18634,'zamzummim_staff',12,0,0,0,0,3,1,366,80,0);
INSERT INTO `item_weapon` VALUES (18635,'melisseus_staff',12,0,0,0,0,3,1,356,81,0);
INSERT INTO `item_weapon` VALUES (18637,'spharai',1,0,0,0,0,4,1,566,40,0);
INSERT INTO `item_weapon` VALUES (18638,'mandau',2,0,0,0,0,1,1,176,46,0);
INSERT INTO `item_weapon` VALUES (18639,'excalibur',3,0,0,0,0,2,1,233,60,0);
INSERT INTO `item_weapon` VALUES (18640,'ragnarok',4,0,0,0,0,2,1,431,110,0);
INSERT INTO `item_weapon` VALUES (18641,'guttler',5,0,0,0,0,2,1,280,69,0);
INSERT INTO `item_weapon` VALUES (18642,'bravura',6,0,0,0,0,2,1,488,124,0);
INSERT INTO `item_weapon` VALUES (18643,'gungnir',8,0,0,0,0,1,1,492,126,0);
INSERT INTO `item_weapon` VALUES (18644,'apocalypse',7,0,0,0,0,2,1,513,130,0);
INSERT INTO `item_weapon` VALUES (18645,'kikoku',9,0,0,0,0,2,1,210,53,0);
INSERT INTO `item_weapon` VALUES (18646,'amanomurakumo',10,0,0,0,0,2,1,437,108,0);
INSERT INTO `item_weapon` VALUES (18647,'mjollnir',11,0,0,0,0,3,1,308,76,0);
INSERT INTO `item_weapon` VALUES (18648,'claustrum',12,0,0,0,0,3,1,390,94,0);
INSERT INTO `item_weapon` VALUES (18649,'annihilator',26,1,0,0,0,1,1,582,62,0);
INSERT INTO `item_weapon` VALUES (18650,'yoichinoyumi',25,4,0,0,0,1,1,524,102,0);
INSERT INTO `item_weapon` VALUES (18651,'spharai',1,0,0,0,0,4,1,566,44,0);
INSERT INTO `item_weapon` VALUES (18652,'mandau',2,0,0,0,0,1,1,176,49,0);
INSERT INTO `item_weapon` VALUES (18653,'excalibur',3,0,0,0,0,2,1,233,64,0);
INSERT INTO `item_weapon` VALUES (18654,'ragnarok',4,0,0,0,0,2,1,431,121,0);
INSERT INTO `item_weapon` VALUES (18655,'guttler',5,0,0,0,0,2,1,280,76,0);
INSERT INTO `item_weapon` VALUES (18656,'bravura',6,0,0,0,0,2,1,488,133,0);
INSERT INTO `item_weapon` VALUES (18657,'gungnir',8,0,0,0,0,1,1,492,133,0);
INSERT INTO `item_weapon` VALUES (18658,'apocalypse',7,0,0,0,0,2,1,513,140,0);
INSERT INTO `item_weapon` VALUES (18659,'kikoku',9,0,0,0,0,2,1,210,56,0);
INSERT INTO `item_weapon` VALUES (18660,'amanomurakumo',10,0,0,0,0,2,1,437,115,0);
INSERT INTO `item_weapon` VALUES (18661,'mjollnir',11,0,0,0,0,3,1,308,81,0);
INSERT INTO `item_weapon` VALUES (18662,'claustrum',12,0,0,0,0,3,1,390,99,0);
INSERT INTO `item_weapon` VALUES (18663,'annihilator',26,1,0,0,0,1,1,582,65,0);
INSERT INTO `item_weapon` VALUES (18664,'yoichinoyumi',25,4,0,0,0,1,1,524,111,0);
INSERT INTO `item_weapon` VALUES (18665,'spharai',1,0,0,0,0,4,1,566,48,0);
INSERT INTO `item_weapon` VALUES (18666,'mandau',2,0,0,0,0,1,1,176,53,0);
INSERT INTO `item_weapon` VALUES (18667,'excalibur',3,0,0,0,0,2,1,233,69,0);
INSERT INTO `item_weapon` VALUES (18668,'ragnarok',4,0,0,0,0,2,1,431,133,0);
INSERT INTO `item_weapon` VALUES (18669,'guttler',5,0,0,0,0,2,1,280,82,0);
INSERT INTO `item_weapon` VALUES (18670,'bravura',6,0,0,0,0,2,1,488,146,0);
INSERT INTO `item_weapon` VALUES (18671,'gungnir',8,0,0,0,0,1,1,492,147,0);
INSERT INTO `item_weapon` VALUES (18672,'apocalypse',7,0,0,0,0,2,1,513,154,0);
INSERT INTO `item_weapon` VALUES (18673,'kikoku',9,0,0,0,0,2,1,210,60,0);
INSERT INTO `item_weapon` VALUES (18674,'amanomurakumo',10,0,0,0,0,2,1,437,124,0);
INSERT INTO `item_weapon` VALUES (18675,'mjollnir',11,0,0,0,0,3,1,308,87,0);
INSERT INTO `item_weapon` VALUES (18676,'claustrum',12,0,0,0,0,3,1,390,106,0);
INSERT INTO `item_weapon` VALUES (18677,'annihilator',26,1,0,0,0,1,1,582,71,0);
INSERT INTO `item_weapon` VALUES (18678,'yoichinoyumi',25,4,0,0,0,1,1,524,118,0);
INSERT INTO `item_weapon` VALUES (18679,'soulgauger_sgr-1',0,0,0,0,0,0,1,240,10,0);
INSERT INTO `item_weapon` VALUES (18680,'b._gauger_plate',0,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (18681,'aht_urhgan_dart',27,0,0,0,0,1,1,168,23,0);
INSERT INTO `item_weapon` VALUES (18682,'lamian_kaman_+1',25,0,0,0,0,1,1,261,20,0);
INSERT INTO `item_weapon` VALUES (18683,'imperial_bow',25,4,0,0,0,1,1,540,75,0);
INSERT INTO `item_weapon` VALUES (18684,'storm_zamburak',26,0,0,0,0,1,1,288,36,0);
INSERT INTO `item_weapon` VALUES (18685,'imperial_kaman',25,0,0,0,0,1,1,360,38,0);
INSERT INTO `item_weapon` VALUES (18686,'imperial_gun',26,1,0,0,0,1,1,600,40,0);
INSERT INTO `item_weapon` VALUES (18687,'hexagun_+1',26,1,0,0,0,1,1,466,31,0);
INSERT INTO `item_weapon` VALUES (18688,'lamian_kaman_-1',25,0,0,0,0,1,1,540,10,0);
INSERT INTO `item_weapon` VALUES (18689,'volunteers_dart',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18690,'mercenarys_dart',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18691,'imperial_dart',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18692,'mamoolbane',27,0,0,0,0,1,1,294,1,0);
INSERT INTO `item_weapon` VALUES (18693,'lamiabane',27,0,0,0,0,1,1,294,1,0);
INSERT INTO `item_weapon` VALUES (18694,'trollbane',27,0,0,0,0,1,1,294,1,0);
INSERT INTO `item_weapon` VALUES (18695,'cerberus_bow',25,4,0,0,0,1,1,600,72,0);
INSERT INTO `item_weapon` VALUES (18696,'paralysis_arrow',25,0,0,0,0,1,1,90,1,0);
INSERT INTO `item_weapon` VALUES (18697,'marid_arrow',25,0,0,0,0,1,1,90,36,0);
INSERT INTO `item_weapon` VALUES (18698,'water_arrow',25,0,0,0,0,1,1,90,27,0);
INSERT INTO `item_weapon` VALUES (18699,'earth_arrow',25,0,0,0,0,1,1,90,27,0);
INSERT INTO `item_weapon` VALUES (18700,'wind_arrow',25,0,0,0,0,1,1,90,27,0);
INSERT INTO `item_weapon` VALUES (18701,'cerberus_bow_+1',25,4,0,0,0,1,1,582,73,0);
INSERT INTO `item_weapon` VALUES (18702,'trump_gun',26,1,0,0,0,1,1,480,28,0);
INSERT INTO `item_weapon` VALUES (18703,'shark_gun',26,1,0,0,0,1,1,582,39,0);
INSERT INTO `item_weapon` VALUES (18704,'darksteel_hexagun',26,1,0,0,0,1,1,480,25,0);
INSERT INTO `item_weapon` VALUES (18705,'dst._hexagun_+1',26,1,0,0,0,1,1,466,26,0);
INSERT INTO `item_weapon` VALUES (18706,'peacemaker',26,1,0,0,0,1,1,270,13,0);
INSERT INTO `item_weapon` VALUES (18707,'fire_bomblet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18708,'snakeeye',27,0,0,0,0,1,1,294,31,0);
INSERT INTO `item_weapon` VALUES (18709,'snakeeye_+1',27,0,0,0,0,1,1,286,32,0);
INSERT INTO `item_weapon` VALUES (18710,'seadog_gun',26,1,0,0,0,1,1,600,25,0);
INSERT INTO `item_weapon` VALUES (18711,'seadog_gun_+1',26,1,0,0,0,1,1,582,26,0);
INSERT INTO `item_weapon` VALUES (18712,'koga_shuriken',27,3,0,0,0,1,1,192,88,0);
INSERT INTO `item_weapon` VALUES (18713,'copper_bullet',26,1,0,0,0,1,1,240,10,0);
INSERT INTO `item_weapon` VALUES (18714,'valis_bow',25,4,0,0,0,1,1,490,71,0);
INSERT INTO `item_weapon` VALUES (18715,'marss_hexagun',26,1,0,0,0,1,1,480,22,0);
INSERT INTO `item_weapon` VALUES (18716,'marss_hexagun_+1',26,1,0,0,0,1,1,466,23,0);
INSERT INTO `item_weapon` VALUES (18717,'perdu_bow',25,0,0,0,0,1,1,360,38,0);
INSERT INTO `item_weapon` VALUES (18718,'perdu_crossbow',26,0,0,0,0,1,1,288,35,0);
INSERT INTO `item_weapon` VALUES (18719,'killer_bow',26,0,0,0,0,1,1,288,36,250);
INSERT INTO `item_weapon` VALUES (18720,'quicksilver',26,1,0,0,0,1,1,480,31,250);
INSERT INTO `item_weapon` VALUES (18721,'soultrapper',0,0,0,0,0,10,1,24320,10,0);
INSERT INTO `item_weapon` VALUES (18722,'blank_soulplate',0,0,0,0,0,0,1,15,0,0);
INSERT INTO `item_weapon` VALUES (18723,'steel_bullet',26,1,0,0,0,1,1,240,70,0);
INSERT INTO `item_weapon` VALUES (18724,'soultrapper_2000',0,0,0,0,0,10,1,23045,10,0);
INSERT INTO `item_weapon` VALUES (18725,'h.s._soul_plate',0,0,0,0,0,0,1,15,0,0);
INSERT INTO `item_weapon` VALUES (18726,'peiste_dart',27,0,0,0,0,1,1,162,15,0);
INSERT INTO `item_weapon` VALUES (18727,'fourth_gun',26,1,0,0,0,1,1,582,37,0);
INSERT INTO `item_weapon` VALUES (18728,'cobra_bow',25,4,0,0,0,1,1,524,77,0);
INSERT INTO `item_weapon` VALUES (18729,'djinn_arm',27,0,0,0,0,1,1,300,8,0);
INSERT INTO `item_weapon` VALUES (18730,'obsidian_arrow',25,0,0,0,0,1,1,90,30,0);
INSERT INTO `item_weapon` VALUES (18731,'automaton_oil',0,10,0,0,0,542,1,84,527,0);
INSERT INTO `item_weapon` VALUES (18732,'automat._oil_+1',0,10,0,0,0,572,1,84,542,0);
INSERT INTO `item_weapon` VALUES (18733,'automat._oil_+2',0,10,0,0,0,602,1,84,557,0);
INSERT INTO `item_weapon` VALUES (18734,'sturms_report',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18735,'sonias_plectrum',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (18736,'fay_gendawa',25,4,0,0,0,1,1,540,72,0);
INSERT INTO `item_weapon` VALUES (18737,'fane_hexagun',26,1,0,0,0,1,1,480,28,0);
INSERT INTO `item_weapon` VALUES (18738,'t.k._arrow',25,0,0,0,0,1,1,50,10,0);
INSERT INTO `item_weapon` VALUES (18739,'irn.msk._bolt',26,0,0,0,0,1,1,140,60,0);
INSERT INTO `item_weapon` VALUES (18740,'cmb.cst._arrow',25,0,0,0,0,1,1,120,40,0);
INSERT INTO `item_weapon` VALUES (18741,'scogans_knuckles',1,0,0,0,0,4,1,576,15,0);
INSERT INTO `item_weapon` VALUES (18742,'puppet_claws',1,0,0,0,0,4,1,546,12,0);
INSERT INTO `item_weapon` VALUES (18743,'darksteel_sainti',1,0,0,0,0,4,1,531,12,0);
INSERT INTO `item_weapon` VALUES (18744,'dst._sainti_+1',1,0,0,0,0,4,1,529,13,0);
INSERT INTO `item_weapon` VALUES (18745,'adaman_sainti',1,0,0,0,0,4,1,531,18,0);
INSERT INTO `item_weapon` VALUES (18746,'gem_sainti',1,0,0,0,0,4,1,529,19,0);
INSERT INTO `item_weapon` VALUES (18747,'smash_cesti',1,0,0,0,0,4,1,528,2,0);
INSERT INTO `item_weapon` VALUES (18748,'hades_sainti',1,0,0,0,0,4,1,531,18,0);
INSERT INTO `item_weapon` VALUES (18749,'hades_sainti_+1',1,0,0,0,0,4,1,529,19,0);
INSERT INTO `item_weapon` VALUES (18750,'black_adargas',1,0,0,0,0,4,1,534,13,0);
INSERT INTO `item_weapon` VALUES (18751,'black_adargas_+1',1,0,0,0,0,4,1,529,14,0);
INSERT INTO `item_weapon` VALUES (18752,'retaliators',1,0,0,0,0,4,1,576,19,0);
INSERT INTO `item_weapon` VALUES (18753,'burning_fists',1,0,0,0,0,4,1,576,16,250);
INSERT INTO `item_weapon` VALUES (18754,'inferno_claws',1,0,0,0,0,4,1,529,15,250);
INSERT INTO `item_weapon` VALUES (18755,'noble_himantes',1,0,0,0,0,4,1,528,4,0);
INSERT INTO `item_weapon` VALUES (18756,'cobra_baghnakhs',1,0,0,0,0,4,1,535,15,0);
INSERT INTO `item_weapon` VALUES (18757,'gnole_sainti',1,0,0,0,0,4,1,531,11,0);
INSERT INTO `item_weapon` VALUES (18758,'gnole_sainti_+1',1,0,0,0,0,4,1,529,12,0);
INSERT INTO `item_weapon` VALUES (18759,'shlng._baghnakhs',1,0,0,0,0,4,1,531,21,0);
INSERT INTO `item_weapon` VALUES (18760,'useshi',1,0,0,0,0,4,1,528,8,0);
INSERT INTO `item_weapon` VALUES (18761,'acantha_shavers',1,0,0,0,0,4,1,531,18,0);
INSERT INTO `item_weapon` VALUES (18762,'custodes',1,0,0,0,0,4,1,528,4,0);
INSERT INTO `item_weapon` VALUES (18763,'trainee_scissors',1,0,0,0,0,4,1,546,1,0);
INSERT INTO `item_weapon` VALUES (18764,'oberons_knuckles',1,0,0,0,0,4,1,576,18,0);
INSERT INTO `item_weapon` VALUES (18765,'oberons_sainti',1,0,0,0,0,4,1,531,15,0);
INSERT INTO `item_weapon` VALUES (18766,'tyro_katars',1,0,0,0,0,1,1,564,6,0);
INSERT INTO `item_weapon` VALUES (18767,'birdbanes',1,0,0,0,0,1,1,564,14,0);
INSERT INTO `item_weapon` VALUES (18768,'poppet_katars',1,0,0,0,0,4,1,564,17,0);
INSERT INTO `item_weapon` VALUES (18769,'severus_claws',1,0,0,0,0,4,1,541,15,0);
INSERT INTO `item_weapon` VALUES (18770,'pygme_sainti',1,0,0,0,0,4,1,531,16,0);
INSERT INTO `item_weapon` VALUES (18771,'lyft_sainti',1,0,0,0,0,4,1,531,18,0);
INSERT INTO `item_weapon` VALUES (18772,'tyro_katars_+1',1,0,0,0,0,1,1,555,7,0);
INSERT INTO `item_weapon` VALUES (18773,'severus_claws_+1',1,0,0,0,0,4,1,536,16,0);
INSERT INTO `item_weapon` VALUES (18774,'savate_fists',1,0,0,0,0,4,1,531,19,0);
INSERT INTO `item_weapon` VALUES (18775,'savate_fists_+1',1,0,0,0,0,4,1,529,20,0);
INSERT INTO `item_weapon` VALUES (18776,'heofon_knuckles',1,0,0,0,0,4,1,566,30,0);
INSERT INTO `item_weapon` VALUES (18777,'magnus_sainti',1,0,0,0,0,4,1,531,10,0);
INSERT INTO `item_weapon` VALUES (18778,'marotte_claws',1,0,0,0,0,4,1,531,22,0);
INSERT INTO `item_weapon` VALUES (18779,'taurine_cesti',1,0,0,0,0,4,1,528,28,0);
INSERT INTO `item_weapon` VALUES (18780,'burattinaios',1,0,0,0,0,4,1,531,29,0);
INSERT INTO `item_weapon` VALUES (18781,'furor_cesti',1,0,0,0,0,4,1,510,22,0);
INSERT INTO `item_weapon` VALUES (18782,'eyra_baghnakhs',1,0,0,0,0,4,1,540,23,0);
INSERT INTO `item_weapon` VALUES (18783,'eyra_baghnakhs_+1',1,0,0,0,0,4,1,537,24,0);
INSERT INTO `item_weapon` VALUES (18784,'metasoma_katars',1,0,0,0,0,4,1,564,30,0);
INSERT INTO `item_weapon` VALUES (18785,'grotesque_cesti',1,0,0,0,0,4,1,480,20,0);
INSERT INTO `item_weapon` VALUES (18786,'girru',1,0,0,0,0,4,1,531,35,0);
INSERT INTO `item_weapon` VALUES (18787,'sharas_fists',1,0,0,0,0,4,1,540,34,0);
INSERT INTO `item_weapon` VALUES (18788,'brawny_adargas',1,0,0,0,0,4,1,534,35,0);
INSERT INTO `item_weapon` VALUES (18789,'marath_baghnakhs',1,0,0,0,0,4,1,540,27,0);
INSERT INTO `item_weapon` VALUES (18790,'shivaji_baghnakhs',1,0,0,0,0,4,1,537,28,0);
INSERT INTO `item_weapon` VALUES (18791,'buzbaz_sainti',1,0,0,0,0,4,1,531,33,0);
INSERT INTO `item_weapon` VALUES (18792,'buzbaz_sainti_+1',1,0,0,0,0,4,1,529,34,0);
INSERT INTO `item_weapon` VALUES (18793,'blutkrallen',1,0,0,0,0,4,1,576,42,0);
INSERT INTO `item_weapon` VALUES (18794,'blutklauen',1,0,0,0,0,4,1,571,43,0);
INSERT INTO `item_weapon` VALUES (18795,'skia_grip',0,0,0,0,0,1,1,999,1,0);         -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (18796,'arctus_grip',0,0,0,0,0,1,1,999,1,0);       -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (18797,'telognophos_grip',0,0,0,0,0,1,1,999,1,0);  -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (18798,'auge_grip',0,0,0,0,0,1,1,999,1,0);         -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (18799,'daduchos_grip',0,0,0,0,0,1,1,999,1,0);     -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (18800,'telopanos_grip',0,0,0,0,0,1,1,999,1,0);    -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (18801,'danger_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18802,'vallus_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18803,'pax_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18804,'uthers_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18805,'amicus_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18806,'gatta_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18807,'gatta_strap_+1',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18808,'verse_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18809,'verse_strap_+1',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18810,'cadushi_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18811,'oneiros_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18812,'ossa_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18813,'ultio_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18814,'salubrious_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18815,'arbuda_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18816,'wizzan_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18817,'furtive_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18818,'dilettantes_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18819,'elders_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18820,'duplus_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18821,'potens_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18822,'dominies_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18823,'volos_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18824,'skrati_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18825,'shamatha_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18826,'umbra_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18827,'oxossi_facon',2,0,0,0,0,1,1,200,50,0);
INSERT INTO `item_weapon` VALUES (18828,'oxossi_facon_+1',2,0,0,0,0,1,1,194,51,0);
INSERT INTO `item_weapon` VALUES (18829,'blustery_dagger',2,0,0,0,0,1,1,205,49,0);
INSERT INTO `item_weapon` VALUES (18830,'gusterion',2,0,0,0,0,1,1,200,50,0);
INSERT INTO `item_weapon` VALUES (18831,'crooners_cithara',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (18832,'apollos_flute',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (18833,'cantabanks_horn',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (18834,'vihuela',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (18835,'starlight_harp',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (18839,'daurdabla',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (18840,'gjallarhorn',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (18841,'templar_mace',11,0,0,0,0,3,1,267,29,0);
INSERT INTO `item_weapon` VALUES (18842,'nmd._moogle_rod',11,0,0,0,0,3,1,288,1,0);
INSERT INTO `item_weapon` VALUES (18843,'flan_smasher',11,0,0,0,0,3,1,291,30,0);
INSERT INTO `item_weapon` VALUES (18844,'miracle_wand',11,0,0,0,0,3,1,264,2,0);
INSERT INTO `item_weapon` VALUES (18845,'miracle_wand_+1',11,0,0,0,0,3,1,264,3,0);
INSERT INTO `item_weapon` VALUES (18846,'battledore',11,0,0,0,0,3,1,264,2,0);
INSERT INTO `item_weapon` VALUES (18847,'seveneyes',11,0,0,0,0,3,1,217,27,0);
INSERT INTO `item_weapon` VALUES (18848,'brass_jadagna',11,0,0,0,0,3,1,340,45,0);
INSERT INTO `item_weapon` VALUES (18849,'brass_jadagna_+1',11,0,0,0,0,3,1,334,46,0);
INSERT INTO `item_weapon` VALUES (18850,'perdu_wand',11,0,0,0,0,3,1,216,34,0);
INSERT INTO `item_weapon` VALUES (18851,'werebuster',11,0,0,0,0,3,1,267,29,250);
INSERT INTO `item_weapon` VALUES (18852,'octave_club',11,0,0,0,0,3,1,264,11,0);
INSERT INTO `item_weapon` VALUES (18853,'spirit_maul',11,0,0,0,0,3,1,324,26,0);
INSERT INTO `item_weapon` VALUES (18854,'fourth_mace',11,0,0,0,0,3,1,288,25,0);
INSERT INTO `item_weapon` VALUES (18855,'trainee_hammer',11,0,0,0,0,3,1,324,1,0);
INSERT INTO `item_weapon` VALUES (18856,'deae_gratia',11,0,0,0,0,3,1,300,35,0);
INSERT INTO `item_weapon` VALUES (18857,'antares',11,0,0,0,0,3,1,217,31,0);
INSERT INTO `item_weapon` VALUES (18858,'flanged_mace',11,0,0,0,0,3,1,300,25,0);
INSERT INTO `item_weapon` VALUES (18859,'kerykeion',11,0,0,0,0,3,1,216,29,0);
INSERT INTO `item_weapon` VALUES (18860,'flanged_mace_+1',11,0,0,0,0,3,1,292,26,0);
INSERT INTO `item_weapon` VALUES (18861,'grandeur',11,0,0,0,0,3,1,310,34,0);
INSERT INTO `item_weapon` VALUES (18862,'clearpath',11,0,0,0,0,3,1,288,27,0);
INSERT INTO `item_weapon` VALUES (18863,'dream_bell',11,0,0,0,0,3,1,216,1,0);
INSERT INTO `item_weapon` VALUES (18864,'dream_bell_+1',11,0,0,0,0,3,1,210,2,0);
INSERT INTO `item_weapon` VALUES (18865,'zonure',11,0,0,0,0,3,1,324,39,0);
INSERT INTO `item_weapon` VALUES (18866,'club_hammer',11,0,0,0,0,3,1,300,1,0);
INSERT INTO `item_weapon` VALUES (18867,'daedalus_hammer',11,0,0,0,0,3,1,300,31,0);
INSERT INTO `item_weapon` VALUES (18868,'lady_bell',11,0,0,0,0,3,1,216,1,0);
INSERT INTO `item_weapon` VALUES (18869,'lady_bell_+1',11,0,0,0,0,3,1,210,2,0);
INSERT INTO `item_weapon` VALUES (18870,'dweomer_maul',11,0,0,0,0,3,1,340,35,0);
INSERT INTO `item_weapon` VALUES (18871,'kitty_rod',11,0,0,0,0,3,1,288,1,0);
INSERT INTO `item_weapon` VALUES (18872,'lyft_ferule',11,0,0,0,0,3,1,216,34,0);
INSERT INTO `item_weapon` VALUES (18873,'brise-os',11,0,0,0,0,3,1,340,47,0);
INSERT INTO `item_weapon` VALUES (18874,'brise-os_+1',11,0,0,0,0,3,1,334,48,0);
INSERT INTO `item_weapon` VALUES (18875,'vodun_mace',11,0,0,0,0,3,1,300,41,0);
INSERT INTO `item_weapon` VALUES (18876,'vodun_mace_+1',11,0,0,0,0,3,1,291,42,0);
INSERT INTO `item_weapon` VALUES (18877,'robur_mace',11,0,0,0,0,3,1,300,49,0);
INSERT INTO `item_weapon` VALUES (18878,'robur_mace_+1',11,0,0,0,0,3,1,291,50,0);
INSERT INTO `item_weapon` VALUES (18879,'rounsey_wand',11,0,0,0,0,3,1,216,1,0);
INSERT INTO `item_weapon` VALUES (18880,'maestros_baton',11,0,0,0,0,3,1,288,1,0);
INSERT INTO `item_weapon` VALUES (18881,'melomane_mallet',11,0,0,0,0,3,1,288,1,0);
INSERT INTO `item_weapon` VALUES (18882,'beaivis_scepter',11,0,0,0,0,3,1,210,47,0);
INSERT INTO `item_weapon` VALUES (18883,'luckitoo',11,0,0,0,0,3,1,340,75,0);
INSERT INTO `item_weapon` VALUES (18884,'vejovis_wand',11,0,0,0,0,3,1,216,55,0);
INSERT INTO `item_weapon` VALUES (18885,'vejovis_wand_+1',11,0,0,0,0,3,1,210,56,0);
INSERT INTO `item_weapon` VALUES (18886,'dhyana_rod',11,0,0,0,0,3,1,288,65,0);
INSERT INTO `item_weapon` VALUES (18887,'dukkha',11,0,0,0,0,3,1,280,66,0);
INSERT INTO `item_weapon` VALUES (18888,'ankylosis_wand',11,0,0,0,0,3,1,288,46,0);
INSERT INTO `item_weapon` VALUES (18889,'momiji_uchiwa',11,0,0,0,0,3,1,216,1,0);  -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (18891,'hannibals_sword',3,0,0,0,0,2,1,240,54,0);
INSERT INTO `item_weapon` VALUES (18892,'corbenic_sword',3,0,0,0,0,2,1,233,53,0);
INSERT INTO `item_weapon` VALUES (18893,'magnus_sword',3,0,0,0,0,2,1,240,41,0);
INSERT INTO `item_weapon` VALUES (18894,'accolade_sword',3,0,0,0,0,2,1,264,56,0);
INSERT INTO `item_weapon` VALUES (18895,'chimeric_fleuret',3,0,0,0,0,1,1,218,51,0);
INSERT INTO `item_weapon` VALUES (18896,'honorbound',3,0,0,0,0,2,1,240,58,0);
INSERT INTO `item_weapon` VALUES (18897,'isador',3,0,0,0,0,2,1,236,57,0);
INSERT INTO `item_weapon` VALUES (18898,'mageblade',3,0,0,0,0,2,1,230,54,0);
INSERT INTO `item_weapon` VALUES (18899,'runic_anelace',3,0,0,0,0,2,1,230,53,0);
INSERT INTO `item_weapon` VALUES (18900,'skeld_sword',3,0,0,0,0,2,1,240,55,0);
INSERT INTO `item_weapon` VALUES (18901,'falcata',3,0,0,0,0,2,1,233,51,0);
INSERT INTO `item_weapon` VALUES (18902,'falcata_+1',3,0,0,0,0,2,1,227,52,0);
INSERT INTO `item_weapon` VALUES (18903,'talekeeper',3,0,0,0,0,1,1,224,55,0);
INSERT INTO `item_weapon` VALUES (18904,'ephemeron',3,0,0,0,0,2,1,213,58,0);
INSERT INTO `item_weapon` VALUES (18905,'swiftwing',3,0,0,0,0,2,1,220,57,0);
INSERT INTO `item_weapon` VALUES (18906,'galenus',3,0,0,0,0,2,1,228,57,0);
INSERT INTO `item_weapon` VALUES (18907,'devourer',3,0,0,0,0,2,1,295,64,0);
INSERT INTO `item_weapon` VALUES (18908,'dhampyr_sword',3,0,0,0,0,2,1,233,53,0);
INSERT INTO `item_weapon` VALUES (18909,'sanus_ensis',3,0,0,0,0,2,1,228,60,0);
INSERT INTO `item_weapon` VALUES (18910,'apaisante',3,0,0,0,0,2,1,228,59,0);
INSERT INTO `item_weapon` VALUES (18911,'apaisante_+1',3,0,0,0,0,2,1,222,60,0);
INSERT INTO `item_weapon` VALUES (18912,'ark_saber',3,0,0,0,0,2,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18913,'ark_sword',3,0,0,0,0,2,1,999,1,0);
INSERT INTO `item_weapon` VALUES (18914,'killers_kilij',3,0,0,0,0,2,1,236,56,0);
INSERT INTO `item_weapon` VALUES (18915,'eradicators_kilij',3,0,0,0,0,2,1,229,57,0);
INSERT INTO `item_weapon` VALUES (18916,'heimdalls_doom',3,0,0,0,0,2,1,236,60,0);
INSERT INTO `item_weapon` VALUES (18921,'taiaha',12,0,0,0,0,3,1,402,79,0);
INSERT INTO `item_weapon` VALUES (18922,'yantok',12,0,0,0,0,3,1,412,37,0);
INSERT INTO `item_weapon` VALUES (18923,'shareeravadi',12,0,0,0,0,3,1,356,67,0);
INSERT INTO `item_weapon` VALUES (18924,'agnis_staff',12,0,0,0,0,3,1,366,49,0);
INSERT INTO `item_weapon` VALUES (18925,'varunas_staff',12,0,0,0,0,3,1,366,49,0);
INSERT INTO `item_weapon` VALUES (18926,'vayus_staff',12,0,0,0,0,3,1,366,49,0);
INSERT INTO `item_weapon` VALUES (18927,'kuberas_staff',12,0,0,0,0,3,1,366,49,0);
INSERT INTO `item_weapon` VALUES (18928,'indras_staff',12,0,0,0,0,3,1,366,49,0);
INSERT INTO `item_weapon` VALUES (18929,'somas_staff',12,0,0,0,0,3,1,366,49,0);
INSERT INTO `item_weapon` VALUES (18930,'suryas_staff',12,0,0,0,0,3,1,366,49,0);
INSERT INTO `item_weapon` VALUES (18931,'yamas_staff',12,0,0,0,0,3,1,366,49,0);
INSERT INTO `item_weapon` VALUES (18932,'sedikutchi',12,0,0,0,0,3,1,402,56,0);
INSERT INTO `item_weapon` VALUES (18933,'harrier',25,4,0,0,0,1,1,524,84,0);
INSERT INTO `item_weapon` VALUES (18934,'condor',25,4,0,0,0,1,1,540,37,0);
INSERT INTO `item_weapon` VALUES (18935,'bateleur',25,4,0,0,0,1,1,524,80,0);
INSERT INTO `item_weapon` VALUES (18936,'sparrowhawk',25,4,0,0,0,1,1,524,60,0);
INSERT INTO `item_weapon` VALUES (18937,'bedlam',26,1,0,0,0,1,1,600,51,0);
INSERT INTO `item_weapon` VALUES (18938,'spitfire',26,1,0,0,0,1,1,660,15,0);
INSERT INTO `item_weapon` VALUES (18939,'mayhem',26,1,0,0,0,1,1,582,45,0);
INSERT INTO `item_weapon` VALUES (18940,'anarchy',26,1,0,0,0,1,1,600,38,0);
INSERT INTO `item_weapon` VALUES (18941,'naigama',7,0,0,0,0,2,1,501,85,0);
INSERT INTO `item_weapon` VALUES (18942,'naigama_+1',7,0,0,0,0,2,1,490,86,0);
INSERT INTO `item_weapon` VALUES (18943,'perdu_sickle',7,0,0,0,0,2,1,501,88,0);
INSERT INTO `item_weapon` VALUES (18944,'death_sickle',7,0,0,0,0,2,1,528,90,250);
INSERT INTO `item_weapon` VALUES (18945,'jet_sickle',7,0,0,0,0,2,1,501,67,0);
INSERT INTO `item_weapon` VALUES (18946,'fourth_zaghnal',7,0,0,0,0,2,1,470,84,0);
INSERT INTO `item_weapon` VALUES (18947,'molioness_sickle',7,0,0,0,0,2,1,501,95,0);
INSERT INTO `item_weapon` VALUES (18948,'enforcer',7,0,0,0,0,2,1,528,95,0);
INSERT INTO `item_weapon` VALUES (18949,'zareehkl_scythe',7,0,0,0,0,2,1,528,91,0);
INSERT INTO `item_weapon` VALUES (18950,'white_joker',7,0,0,0,0,2,1,501,89,0);
INSERT INTO `item_weapon` VALUES (18951,'vendetta',7,0,0,0,0,2,1,528,97,0);
INSERT INTO `item_weapon` VALUES (18952,'faucheuse',7,0,0,0,0,2,1,480,87,0);
INSERT INTO `item_weapon` VALUES (18953,'beluga',7,0,0,0,0,2,1,501,63,0);
INSERT INTO `item_weapon` VALUES (18954,'ogre_sickle',7,0,0,0,0,2,1,501,80,0);
INSERT INTO `item_weapon` VALUES (18955,'dweomer_scythe',7,0,0,0,0,2,1,528,92,0);
INSERT INTO `item_weapon` VALUES (18956,'serpette',7,0,0,0,0,2,1,528,32,0);
INSERT INTO `item_weapon` VALUES (18957,'smiting_scythe',7,0,0,0,0,2,1,528,81,0);
INSERT INTO `item_weapon` VALUES (18958,'lyft_scythe',7,0,0,0,0,2,1,528,98,0);
INSERT INTO `item_weapon` VALUES (18959,'serpette_+1',7,0,0,0,0,2,1,513,33,0);
INSERT INTO `item_weapon` VALUES (18960,'smiting_scythe_+1',7,0,0,0,0,2,1,513,82,0);
INSERT INTO `item_weapon` VALUES (18961,'plaga_scythe',7,0,0,0,0,2,1,528,106,0);
INSERT INTO `item_weapon` VALUES (18962,'rusty_zaghnal',7,0,0,0,0,2,1,480,60,0);
INSERT INTO `item_weapon` VALUES (18963,'gleaming_zaghnal',7,0,0,0,0,2,1,480,90,0);
INSERT INTO `item_weapon` VALUES (18964,'dire_scythe',7,0,0,0,0,2,1,528,99,0);
INSERT INTO `item_weapon` VALUES (18965,'dire_scythe_+1',7,0,0,0,0,2,1,513,100,0);
INSERT INTO `item_weapon` VALUES (18966,'crisis_scythe',7,0,0,0,0,2,1,513,118,0);
INSERT INTO `item_weapon` VALUES (18967,'magnus_scythe',7,0,0,0,0,2,1,528,91,0);
INSERT INTO `item_weapon` VALUES (18968,'bounty_sickle',7,0,0,0,0,2,1,501,94,0);
INSERT INTO `item_weapon` VALUES (18969,'terpsichore',2,0,0,0,0,1,1,205,31,0);
INSERT INTO `item_weapon` VALUES (18970,'tupsimati',12,0,0,0,0,3,1,402,62,0);
INSERT INTO `item_weapon` VALUES (18971,'conqueror',6,0,0,0,0,2,1,504,93,0);
INSERT INTO `item_weapon` VALUES (18972,'glanzfaust',1,0,0,0,0,4,1,576,20,0);
INSERT INTO `item_weapon` VALUES (18973,'yagrush',11,0,0,0,0,3,1,267,43,0);
INSERT INTO `item_weapon` VALUES (18974,'laevateinn',12,0,0,0,0,3,1,402,62,0);
INSERT INTO `item_weapon` VALUES (18975,'murgleis',3,0,0,0,0,2,1,224,40,0);
INSERT INTO `item_weapon` VALUES (18976,'vajra',2,0,0,0,0,1,1,200,31,0);
INSERT INTO `item_weapon` VALUES (18977,'burtgang',3,0,0,0,0,2,1,264,46,0);
INSERT INTO `item_weapon` VALUES (18978,'liberator',7,0,0,0,0,2,1,528,93,0);
INSERT INTO `item_weapon` VALUES (18979,'aymur',5,0,0,0,0,2,1,312,50,0);
INSERT INTO `item_weapon` VALUES (18980,'carnwenhan',2,0,0,0,0,1,1,186,29,0);
INSERT INTO `item_weapon` VALUES (18981,'gastraphetes',26,0,0,0,0,1,1,288,39,0);
INSERT INTO `item_weapon` VALUES (18982,'kogarasumaru',10,0,0,0,0,2,1,450,81,0);
INSERT INTO `item_weapon` VALUES (18983,'nagi',9,0,0,0,0,2,1,227,37,0);
INSERT INTO `item_weapon` VALUES (18984,'ryunohige',8,0,0,0,0,1,1,492,91,0);
INSERT INTO `item_weapon` VALUES (18985,'nirvana',12,0,0,0,0,3,1,402,62,0);
INSERT INTO `item_weapon` VALUES (18986,'tizona',3,0,0,0,0,2,1,236,42,0);
INSERT INTO `item_weapon` VALUES (18987,'death_penalty',26,1,0,0,0,1,1,480,40,0);
INSERT INTO `item_weapon` VALUES (18988,'kenkonken',1,0,0,0,0,4,1,529,17,0);
INSERT INTO `item_weapon` VALUES (18989,'terpsichore',2,0,0,0,0,1,1,205,31,0);
INSERT INTO `item_weapon` VALUES (18990,'tupsimati',12,0,0,0,0,3,1,402,62,0);
INSERT INTO `item_weapon` VALUES (18991,'conqueror',6,0,0,0,0,2,1,504,93,0);
INSERT INTO `item_weapon` VALUES (18992,'glanzfaust',1,0,0,0,0,4,1,576,20,0);
INSERT INTO `item_weapon` VALUES (18993,'yagrush',11,0,0,0,0,3,1,267,43,0);
INSERT INTO `item_weapon` VALUES (18994,'laevateinn',12,0,0,0,0,3,1,402,62,0);
INSERT INTO `item_weapon` VALUES (18995,'murgleis',3,0,0,0,0,2,1,224,40,0);
INSERT INTO `item_weapon` VALUES (18996,'vajra',2,0,0,0,0,1,1,200,31,0);
INSERT INTO `item_weapon` VALUES (18997,'burtgang',3,0,0,0,0,2,1,264,46,0);
INSERT INTO `item_weapon` VALUES (18998,'liberator',7,0,0,0,0,2,1,528,93,0);
INSERT INTO `item_weapon` VALUES (18999,'aymur',5,0,0,0,0,2,1,312,50,0);
INSERT INTO `item_weapon` VALUES (19000,'carnwenhan',2,0,0,0,0,1,1,186,29,0);
INSERT INTO `item_weapon` VALUES (19001,'gastraphetes',26,0,0,0,0,1,1,432,51,0);
INSERT INTO `item_weapon` VALUES (19002,'kogarasumaru',10,0,0,0,0,2,1,450,81,0);
INSERT INTO `item_weapon` VALUES (19003,'nagi',9,0,0,0,0,2,1,227,37,0);
INSERT INTO `item_weapon` VALUES (19004,'ryunohige',8,0,0,0,0,1,1,492,91,0);
INSERT INTO `item_weapon` VALUES (19005,'nirvana',12,0,0,0,0,3,1,402,62,0);
INSERT INTO `item_weapon` VALUES (19006,'tizona',3,0,0,0,0,2,1,236,42,0);
INSERT INTO `item_weapon` VALUES (19007,'death_penalty',26,1,0,0,0,1,1,480,40,0);
INSERT INTO `item_weapon` VALUES (19008,'kenkonken',1,0,0,0,0,4,1,529,17,0);
INSERT INTO `item_weapon` VALUES (19009,'brass_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19010,'brass_grip_+1',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19011,'lizard_leather_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19012,'lizard_leather_strap_+1',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19013,'mythril_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19014,'mythril_grip_+1',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19015,'raptor_leather_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19016,'raptor_leather_strap_+1',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19017,'bugard_leather_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19018,'bugard_leather_strap_+1',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19019,'platinum_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19020,'platinum_grip_+1',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19021,'katana_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19022,'axe_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19023,'staff_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19024,'sword_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19025,'pole_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19026,'spear_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19027,'claymore_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19028,'magic_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19029,'brave_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19030,'wise_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19031,'fire_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19032,'water_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19033,'wind_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19034,'ice_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19035,'thunder_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19036,'earth_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19037,'light_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19038,'dark_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19039,'orca_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19040,'shark_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19041,'rose_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19042,'ariesian_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19043,'tenax_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19044,'disciple_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19045,'succubus_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19046,'reaver_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19047,'reaver_grip_+1',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19048,'reign_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19049,'vivid_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19050,'eisen_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19051,'vivid_strap_+1',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19052,'divinus_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19053,'curatio_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19054,'fulcio_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19055,'macero_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19056,'elementa_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19057,'caecus_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19058,'vox_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19059,'quire_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (19060,'conqueror',6,0,0,0,0,2,1,504,106,0);
INSERT INTO `item_weapon` VALUES (19061,'glanzfaust',1,0,0,0,0,4,1,576,32,0);
INSERT INTO `item_weapon` VALUES (19062,'yagrush',11,0,0,0,0,3,1,267,53,0);
INSERT INTO `item_weapon` VALUES (19063,'laevateinn',12,0,0,0,0,3,1,402,78,0);
INSERT INTO `item_weapon` VALUES (19064,'murgleis',3,0,0,0,0,2,1,224,46,0);
INSERT INTO `item_weapon` VALUES (19065,'vajra',2,0,0,0,0,1,1,200,40,0);
INSERT INTO `item_weapon` VALUES (19066,'burtgang',3,0,0,0,0,2,1,264,53,0);
INSERT INTO `item_weapon` VALUES (19067,'liberator',7,0,0,0,0,2,1,528,108,0);
INSERT INTO `item_weapon` VALUES (19068,'aymur',5,0,0,0,0,2,1,312,61,0);
INSERT INTO `item_weapon` VALUES (19069,'carnwenhan',2,0,0,0,0,1,1,186,36,0);
INSERT INTO `item_weapon` VALUES (19070,'gastraphetes',26,0,0,0,0,1,1,432,56,0);
INSERT INTO `item_weapon` VALUES (19071,'kogarasumaru',10,0,0,0,0,2,1,450,91,0);
INSERT INTO `item_weapon` VALUES (19072,'nagi',9,0,0,0,0,2,1,227,45,0);
INSERT INTO `item_weapon` VALUES (19073,'ryunohige',8,0,0,0,0,1,1,492,103,0);
INSERT INTO `item_weapon` VALUES (19074,'nirvana',12,0,0,0,0,3,1,402,78,0);
INSERT INTO `item_weapon` VALUES (19075,'tizona',3,0,0,0,0,2,1,236,48,0);
INSERT INTO `item_weapon` VALUES (19076,'death_penalty',26,1,0,0,0,1,1,480,50,0);
INSERT INTO `item_weapon` VALUES (19077,'kenkonken',1,0,0,0,0,4,1,529,26,0);
INSERT INTO `item_weapon` VALUES (19078,'terpsichore',2,0,0,0,0,1,1,205,40,0);
INSERT INTO `item_weapon` VALUES (19079,'tupsimati',12,0,0,0,0,3,1,402,78,0);
INSERT INTO `item_weapon` VALUES (19080,'conqueror',6,0,0,0,0,2,1,504,120,0);
INSERT INTO `item_weapon` VALUES (19081,'glanzfaust',1,0,0,0,0,4,1,576,38,0);
INSERT INTO `item_weapon` VALUES (19082,'yagrush',11,0,0,0,0,3,1,267,59,0);
INSERT INTO `item_weapon` VALUES (19083,'laevateinn',12,0,0,0,0,3,1,402,85,0);
INSERT INTO `item_weapon` VALUES (19084,'murgleis',3,0,0,0,0,2,1,224,52,0);
INSERT INTO `item_weapon` VALUES (19085,'vajra',2,0,0,0,0,1,1,200,43,0);
INSERT INTO `item_weapon` VALUES (19086,'burtgang',3,0,0,0,0,2,1,264,60,0);
INSERT INTO `item_weapon` VALUES (19087,'liberator',7,0,0,0,0,2,1,528,122,0);
INSERT INTO `item_weapon` VALUES (19088,'aymur',5,0,0,0,0,2,1,312,69,0);
INSERT INTO `item_weapon` VALUES (19089,'carnwenhan',2,0,0,0,0,1,1,186,39,0);
INSERT INTO `item_weapon` VALUES (19090,'gastraphetes',26,0,0,0,0,1,1,432,62,0);
INSERT INTO `item_weapon` VALUES (19091,'kogarasumaru',10,0,0,0,0,2,1,450,104,0);
INSERT INTO `item_weapon` VALUES (19092,'nagi',9,0,0,0,0,2,1,227,51,0);
INSERT INTO `item_weapon` VALUES (19093,'ryunohige',8,0,0,0,0,1,1,492,118,0);
INSERT INTO `item_weapon` VALUES (19094,'nirvana',12,0,0,0,0,3,1,402,85,0);
INSERT INTO `item_weapon` VALUES (19095,'tizona',3,0,0,0,0,2,1,236,54,0);
INSERT INTO `item_weapon` VALUES (19096,'death_penalty',26,1,0,0,0,1,1,480,52,0);
INSERT INTO `item_weapon` VALUES (19097,'kenkonken',1,0,0,0,0,4,1,529,32,0);
INSERT INTO `item_weapon` VALUES (19098,'terpsichore',2,0,0,0,0,1,1,205,43,0);
INSERT INTO `item_weapon` VALUES (19099,'tupsimati',12,0,0,0,0,3,1,402,85,0);
INSERT INTO `item_weapon` VALUES (19100,'cobra_knife',2,0,0,0,0,1,1,171,25,0);
INSERT INTO `item_weapon` VALUES (19101,'trainee_knife',2,0,0,0,0,1,1,200,1,0);
INSERT INTO `item_weapon` VALUES (19102,'main_gauche',2,0,0,0,0,1,1,205,27,250);
INSERT INTO `item_weapon` VALUES (19103,'darksteel_jambiya',2,0,0,0,0,1,1,201,20,0);
INSERT INTO `item_weapon` VALUES (19104,'dst._jambiya_+1',2,0,0,0,0,1,1,194,21,0);
INSERT INTO `item_weapon` VALUES (19105,'thugs_jambiya',2,0,0,0,0,1,1,201,13,0);
INSERT INTO `item_weapon` VALUES (19106,'thugs_jambiya_+1',2,0,0,0,0,1,1,194,14,0);
INSERT INTO `item_weapon` VALUES (19107,'azoth',2,0,0,0,0,1,1,210,35,0);
INSERT INTO `item_weapon` VALUES (19108,'zareehkl_jambiya',2,0,0,0,0,1,1,201,31,0);
INSERT INTO `item_weapon` VALUES (19109,'trilling_dagger',2,0,0,0,0,1,1,186,28,0);
INSERT INTO `item_weapon` VALUES (19110,'trainees_needle',2,0,0,0,0,1,1,200,1,0);
INSERT INTO `item_weapon` VALUES (19111,'silktone',2,0,0,0,0,1,1,195,28,0);
INSERT INTO `item_weapon` VALUES (19112,'farseer',2,0,0,0,0,1,1,183,26,0);
INSERT INTO `item_weapon` VALUES (19113,'ermines_tail',2,0,0,0,0,1,1,194,34,0);
INSERT INTO `item_weapon` VALUES (19114,'galkan_dagger',2,0,0,0,0,1,1,186,16,0);
INSERT INTO `item_weapon` VALUES (19115,'fane_baselard',2,0,0,0,0,1,1,186,22,0);
INSERT INTO `item_weapon` VALUES (19116,'dweomer_knife',2,0,0,0,0,1,1,195,25,0);
INSERT INTO `item_weapon` VALUES (19117,'ogre_jambiya',2,0,0,0,0,1,1,201,22,0);
INSERT INTO `item_weapon` VALUES (19118,'machismo',2,0,0,0,0,1,1,196,34,0);
INSERT INTO `item_weapon` VALUES (19119,'ranging_knife',2,0,0,0,0,1,1,195,7,0);
INSERT INTO `item_weapon` VALUES (19120,'avis',2,0,0,0,0,1,1,201,23,0);
INSERT INTO `item_weapon` VALUES (19121,'sleight_kukri',2,0,0,0,0,1,1,150,19,0);
INSERT INTO `item_weapon` VALUES (19122,'coursers_pugio',2,0,0,0,0,1,1,195,16,0);
INSERT INTO `item_weapon` VALUES (19123,'cinquedea',2,0,0,0,0,1,1,156,25,0);
INSERT INTO `item_weapon` VALUES (19124,'creve-coeur',2,0,0,0,0,1,1,201,30,0);
INSERT INTO `item_weapon` VALUES (19125,'lyft_jambiya',2,0,0,0,0,1,1,201,33,0);
INSERT INTO `item_weapon` VALUES (19126,'papilio_kirpan',2,0,0,0,0,1,1,201,29,0);
INSERT INTO `item_weapon` VALUES (19127,'ranging_knife_+1',2,0,0,0,0,1,1,190,8,0);
INSERT INTO `item_weapon` VALUES (19128,'edgeless_knife',2,0,0,0,0,1,1,195,1,0);
INSERT INTO `item_weapon` VALUES (19129,'rapidus_sax',2,0,0,0,0,1,1,150,32,0);
INSERT INTO `item_weapon` VALUES (19130,'clement_skean',2,0,0,0,0,1,1,176,39,0);
INSERT INTO `item_weapon` VALUES (19131,'magnus_dagger',2,0,0,0,0,1,1,176,29,0);
INSERT INTO `item_weapon` VALUES (19132,'twilight_knife',2,0,0,0,0,1,1,190,40,0);
INSERT INTO `item_weapon` VALUES (19133,'triplus_dagger',2,0,0,0,0,1,1,176,38,0);
INSERT INTO `item_weapon` VALUES (19134,'felibres_dague',2,0,0,0,0,1,1,195,38,0);
INSERT INTO `item_weapon` VALUES (19135,'acinaces',2,0,0,0,0,1,1,201,41,0);
INSERT INTO `item_weapon` VALUES (19136,'phurba',2,0,0,0,0,1,1,190,44,0);
INSERT INTO `item_weapon` VALUES (19137,'angr_harpe',2,0,0,0,0,1,1,210,46,0);
INSERT INTO `item_weapon` VALUES (19138,'verus_knife',2,0,0,0,0,1,1,201,41,0);
INSERT INTO `item_weapon` VALUES (19139,'verus_knife_+1',2,0,0,0,0,1,1,194,42,0);
INSERT INTO `item_weapon` VALUES (19140,'mantodea_harpe',2,0,0,0,0,1,1,210,46,0);
INSERT INTO `item_weapon` VALUES (19141,'oneiros_knife',2,0,0,0,0,1,1,150,30,0);
INSERT INTO `item_weapon` VALUES (19142,'gnadgott',2,0,0,0,0,1,1,186,42,0);
INSERT INTO `item_weapon` VALUES (19143,'lux_pugio',2,0,0,0,0,1,1,195,48,0);
INSERT INTO `item_weapon` VALUES (19144,'coruscanti',2,0,0,0,0,1,1,189,49,0);
INSERT INTO `item_weapon` VALUES (19145,'asteria',2,0,0,0,0,1,1,200,50,0);
INSERT INTO `item_weapon` VALUES (19146,'supernal_knife',2,0,0,0,0,1,1,211,49,0);
INSERT INTO `item_weapon` VALUES (19147,'janamaraka',2,0,0,0,0,1,1,195,49,0);
INSERT INTO `item_weapon` VALUES (19148,'pugiunculus',2,0,0,0,0,1,1,150,37,0);
INSERT INTO `item_weapon` VALUES (19149,'strategema_knife',2,0,0,0,0,1,1,201,45,0);
INSERT INTO `item_weapon` VALUES (19150,'cobra_claymore',4,0,0,0,0,2,1,405,63,0);
INSERT INTO `item_weapon` VALUES (19151,'bahadur',4,0,0,0,0,2,1,489,84,0);
INSERT INTO `item_weapon` VALUES (19152,'bahadur_+1',4,0,0,0,0,2,1,474,85,0);
INSERT INTO `item_weapon` VALUES (19153,'naglering',4,0,0,0,0,2,1,501,85,0);
INSERT INTO `item_weapon` VALUES (19154,'ferrara',4,0,0,0,0,2,1,387,74,0);
INSERT INTO `item_weapon` VALUES (19155,'cruadin',4,0,0,0,0,2,1,480,83,0);
INSERT INTO `item_weapon` VALUES (19156,'balisarde',4,0,0,0,0,2,1,456,80,0);
INSERT INTO `item_weapon` VALUES (19157,'surviver',4,0,0,0,0,2,1,444,19,0);
INSERT INTO `item_weapon` VALUES (19158,'scheherazade',4,0,0,0,0,2,1,430,76,0);
INSERT INTO `item_weapon` VALUES (19159,'galatyn',4,0,0,0,0,2,1,494,85,0);
INSERT INTO `item_weapon` VALUES (19160,'estramacon',4,0,0,0,0,2,1,444,28,0);
INSERT INTO `item_weapon` VALUES (19161,'lyft_claymore',4,0,0,0,0,2,1,444,81,0);
INSERT INTO `item_weapon` VALUES (19162,'dull_claymore',4,0,0,0,0,2,1,444,1,0);
INSERT INTO `item_weapon` VALUES (19163,'nightfall',4,0,0,0,0,2,1,444,85,0);
INSERT INTO `item_weapon` VALUES (19164,'ferus_algol',4,0,0,0,0,2,1,480,94,0);
INSERT INTO `item_weapon` VALUES (19165,'cratus_sword',4,0,0,0,0,2,1,480,88,0);
INSERT INTO `item_weapon` VALUES (19166,'cratus_sword_+1',4,0,0,0,0,2,1,466,89,0);
INSERT INTO `item_weapon` VALUES (19167,'khloros_blade',4,0,0,0,0,2,1,431,95,0);
INSERT INTO `item_weapon` VALUES (19168,'magnus_claymore',4,0,0,0,0,2,1,444,77,0);
INSERT INTO `item_weapon` VALUES (19169,'kriegsmesser',4,0,0,0,0,2,1,456,110,0);
INSERT INTO `item_weapon` VALUES (19170,'kardia_faussar',4,0,0,0,0,2,1,480,106,0);
INSERT INTO `item_weapon` VALUES (19171,'kardia_faussar_+1',4,0,0,0,0,2,1,466,107,0);
INSERT INTO `item_weapon` VALUES (19172,'jing._greatsword',4,0,0,0,0,2,1,504,116,0);
INSERT INTO `item_weapon` VALUES (19173,'gram',4,0,0,0,0,2,1,480,126,0);
INSERT INTO `item_weapon` VALUES (19174,'borealis',4,0,0,0,0,2,1,480,129,0);
INSERT INTO `item_weapon` VALUES (19175,'hoarfrost_blade',4,0,0,0,0,2,1,480,126,0);
INSERT INTO `item_weapon` VALUES (19176,'irasya',4,0,0,0,0,2,1,480,132,0);
INSERT INTO `item_weapon` VALUES (19177,'etourdissante',4,0,0,0,0,2,1,456,120,0);
INSERT INTO `item_weapon` VALUES (19178,'etourdissante_+1',4,0,0,0,0,2,1,443,121,0);
INSERT INTO `item_weapon` VALUES (19179,'dervish_sword',4,0,0,0,0,2,1,504,130,0);
INSERT INTO `item_weapon` VALUES (19180,'omphalos_bullet',26,1,0,0,0,1,1,240,89,0);
INSERT INTO `item_weapon` VALUES (19181,'moogles_largesse',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19182,'ruszor_arrow',25,0,0,0,0,1,1,90,46,0);
INSERT INTO `item_weapon` VALUES (19183,'drk._adm._bolt',26,0,0,0,0,1,1,192,67,0);
INSERT INTO `item_weapon` VALUES (19184,'drk._adm._bullet',26,1,0,0,0,1,1,240,105,0);
INSERT INTO `item_weapon` VALUES (19185,'automat._oil_+3',0,10,0,0,0,0,1,84,572,0);
INSERT INTO `item_weapon` VALUES (19186,'tiny_tathlum',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19187,'murti_bow',25,0,0,0,0,1,1,524,91,0);
INSERT INTO `item_weapon` VALUES (19188,'killer_shortbow',25,0,0,0,0,1,1,296,39,0);
INSERT INTO `item_weapon` VALUES (19189,'virtus_crossbow',26,0,0,0,0,1,1,436,60,0);
INSERT INTO `item_weapon` VALUES (19190,'fluid_crossbow',26,0,0,0,0,1,1,188,20,0);
INSERT INTO `item_weapon` VALUES (19191,'exequy_gun',26,1,0,0,0,1,1,582,52,0);
INSERT INTO `item_weapon` VALUES (19192,'awildas_gun',26,1,0,0,0,1,1,210,5,0);
INSERT INTO `item_weapon` VALUES (19193,'aeolus_arrow',25,0,0,0,0,1,1,90,46,0);
INSERT INTO `item_weapon` VALUES (19194,'vertex_bolt',26,0,0,0,0,1,1,144,68,0);
INSERT INTO `item_weapon` VALUES (19195,'antlion_arrow',25,0,0,0,0,1,1,90,41,0);
INSERT INTO `item_weapon` VALUES (19196,'darkling_bolt',26,0,0,0,0,1,1,192,47,0);
INSERT INTO `item_weapon` VALUES (19197,'fusion_bolt',26,0,0,0,0,1,1,192,57,0);
INSERT INTO `item_weapon` VALUES (19198,'dweomer_bullet',26,1,0,0,0,1,1,240,90,0);
INSERT INTO `item_weapon` VALUES (19199,'oberons_bullet',26,1,0,0,0,1,1,240,77,0);
INSERT INTO `item_weapon` VALUES (19200,'black_bolt',26,0,0,0,0,1,1,192,45,0);
INSERT INTO `item_weapon` VALUES (19201,'electrum_bullet',26,1,0,0,0,1,1,240,51,0);
INSERT INTO `item_weapon` VALUES (19202,'smart_grenade',27,0,0,0,0,1,1,300,42,0);
INSERT INTO `item_weapon` VALUES (19203,'war_hoop',27,0,0,0,0,1,1,286,21,0);
INSERT INTO `item_weapon` VALUES (19204,'fiendtrapper',0,0,0,0,0,10,1,23045,10,0);
INSERT INTO `item_weapon` VALUES (19205,'blank_f._plate',0,0,0,0,0,0,1,15,0,0);
INSERT INTO `item_weapon` VALUES (19206,'silver_cassandra',26,1,0,0,0,1,1,480,33,0);
INSERT INTO `item_weapon` VALUES (19207,'great_cassandra',26,1,0,0,0,1,1,466,34,0);
INSERT INTO `item_weapon` VALUES (19208,'grand_crossbow',26,0,0,0,0,1,1,288,38,0);
INSERT INTO `item_weapon` VALUES (19209,'molybdosis',26,0,242,0,0,1,1,480,103,0);
INSERT INTO `item_weapon` VALUES (19210,'stygian_ash',27,0,0,0,0,1,1,168,21,0);
INSERT INTO `item_weapon` VALUES (19211,'reacton_arm',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19212,'black_tathlum',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19213,'white_tathlum',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19214,'fullmetal_bullet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19215,'amanokakoyumi',25,0,0,0,0,1,1,524,69,0);
INSERT INTO `item_weapon` VALUES (19216,'failnaught',25,0,0,0,0,1,1,582,72,0);
INSERT INTO `item_weapon` VALUES (19217,'basilisk',26,1,0,0,0,1,1,582,39,0);
INSERT INTO `item_weapon` VALUES (19218,'murderer',26,1,0,0,0,1,1,600,38,0);
INSERT INTO `item_weapon` VALUES (19219,'iwatsubute',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19220,'goblin_cracker',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19221,'firefly',26,1,0,0,0,1,1,600,11,0);
INSERT INTO `item_weapon` VALUES (19222,'wurger',25,0,0,0,0,1,1,540,35,0);
INSERT INTO `item_weapon` VALUES (19223,'attar_of_roses',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19224,'musketoon',26,1,0,0,0,1,1,600,9,0);
INSERT INTO `item_weapon` VALUES (19225,'musketoon_+1',26,1,0,0,0,1,1,582,10,0);
INSERT INTO `item_weapon` VALUES (19226,'blunderbuss',26,1,0,0,0,1,1,600,37,0);
INSERT INTO `item_weapon` VALUES (19227,'blunderbuss_+1',26,1,0,0,0,1,1,582,38,0);
INSERT INTO `item_weapon` VALUES (19228,'paktong_bullet',26,1,0,0,0,1,1,240,50,0);
INSERT INTO `item_weapon` VALUES (19229,'tin_bullet',26,1,0,0,0,1,1,240,8,0);
INSERT INTO `item_weapon` VALUES (19230,'nous_arbalest',26,0,0,0,0,1,1,288,20,0);
INSERT INTO `item_weapon` VALUES (19231,'trackers_bow',26,0,0,0,0,1,1,288,26,0);
INSERT INTO `item_weapon` VALUES (19232,'octant',26,0,0,0,0,1,1,194,24,0);
INSERT INTO `item_weapon` VALUES (19233,'lyft_crossbow',26,0,0,0,0,1,1,144,19,0);
INSERT INTO `item_weapon` VALUES (19234,'lyft_hexagun',26,1,0,0,0,1,1,480,34,0);
INSERT INTO `item_weapon` VALUES (19235,'veuglaire',26,1,0,0,0,1,1,480,35,0);
INSERT INTO `item_weapon` VALUES (19236,'hightail_bullet',26,1,0,0,0,1,1,240,89,0);
INSERT INTO `item_weapon` VALUES (19237,'slick_dart',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19238,'jasper_tathlum',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19239,'astrolabe',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19240,'aumoniere',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19241,'trackers_bow_+1',26,0,0,0,0,1,1,280,27,0);
INSERT INTO `item_weapon` VALUES (19242,'aumoniere_+1',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19243,'brio_dart',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19244,'verthandis_gem',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19245,'jinx_ampulla',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19246,'moggiebag',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19247,'savants_treatise',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19248,'lucky_coin',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19249,'thew_bomblet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19250,'witchstone',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19251,'pet_roborant',255,0,0,0,0,0,1,84,0,0);
INSERT INTO `item_weapon` VALUES (19252,'pet_poultice',255,0,0,0,0,0,1,84,6,0);
INSERT INTO `item_weapon` VALUES (19253,'ravagers_orb',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19254,'tantra_tathlum',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19255,'mavi_tathlum',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19256,'charis_feather',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19257,'incantor_stone',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19258,'qirmiz_tathlum',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19259,'clarus_stone',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19260,'raiders_bmrng.',27,0,0,0,0,3,1,286,43,0);
INSERT INTO `item_weapon` VALUES (19261,'jinx_discus',27,0,0,0,0,1,1,196,24,0);
INSERT INTO `item_weapon` VALUES (19262,'magnus_stone',0,0,0,0,0,0,1,5,0,0);
INSERT INTO `item_weapon` VALUES (19263,'amazon_bow',25,4,0,0,0,1,1,600,79,0);
INSERT INTO `item_weapon` VALUES (19264,'amazon_bow_+1',25,4,0,0,0,1,1,582,80,0);
INSERT INTO `item_weapon` VALUES (19265,'darkwing',26,0,0,0,0,1,1,288,40,0);
INSERT INTO `item_weapon` VALUES (19266,'darkwing_+1',26,0,0,0,0,1,1,280,41,0);
INSERT INTO `item_weapon` VALUES (19267,'ribauldequin',26,1,0,0,0,1,1,600,42,0);
INSERT INTO `item_weapon` VALUES (19268,'ribauldequin_+1',26,1,0,0,0,1,1,582,43,0);
INSERT INTO `item_weapon` VALUES (19269,'leisure_musk',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19270,'quartz_tathlum',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19271,'osoraku',9,0,0,0,0,2,1,227,37,0);
INSERT INTO `item_weapon` VALUES (19272,'yagentoshiro',9,0,0,0,0,2,1,222,34,0);
INSERT INTO `item_weapon` VALUES (19273,'onishibari',9,0,0,0,0,2,1,185,28,0);
INSERT INTO `item_weapon` VALUES (19274,'trainee_burin',9,0,0,0,0,2,1,190,1,0);
INSERT INTO `item_weapon` VALUES (19275,'tsukumo',9,0,0,0,0,2,1,190,23,0);
INSERT INTO `item_weapon` VALUES (19276,'midare',9,0,0,0,0,2,1,227,20,0);
INSERT INTO `item_weapon` VALUES (19277,'tsugumi',9,0,0,0,0,2,1,160,19,0);
INSERT INTO `item_weapon` VALUES (19278,'fuchingiri',9,0,0,0,0,2,1,223,38,0);
INSERT INTO `item_weapon` VALUES (19279,'musanto',9,0,0,0,0,2,1,222,37,0);
INSERT INTO `item_weapon` VALUES (19280,'narigitsune',9,0,0,0,0,2,1,227,38,0);
INSERT INTO `item_weapon` VALUES (19281,'midare_+1',9,0,0,0,0,2,1,222,21,0);
INSERT INTO `item_weapon` VALUES (19282,'hochomasamune',9,0,0,0,0,2,1,222,45,0);
INSERT INTO `item_weapon` VALUES (19283,'rusty_kunai',9,0,0,0,0,2,1,190,20,0);
INSERT INTO `item_weapon` VALUES (19284,'hiwa',9,0,0,0,0,2,1,190,32,0);
INSERT INTO `item_weapon` VALUES (19285,'kakko',9,0,0,0,0,2,1,227,40,0);
INSERT INTO `item_weapon` VALUES (19286,'kakko_+1',9,0,0,0,0,2,1,222,41,0);
INSERT INTO `item_weapon` VALUES (19287,'kamome',9,0,0,0,0,2,1,180,39,0);
INSERT INTO `item_weapon` VALUES (19288,'sekirei',9,0,0,0,0,2,1,210,46,0);
INSERT INTO `item_weapon` VALUES (19289,'toki',9,0,0,0,0,2,1,210,35,0);
INSERT INTO `item_weapon` VALUES (19290,'aizenkunitoshi',9,0,0,0,0,2,1,227,43,0);
INSERT INTO `item_weapon` VALUES (19291,'oirandori',9,0,0,0,0,2,1,190,44,0);
INSERT INTO `item_weapon` VALUES (19292,'kogara',9,0,0,0,0,2,1,190,40,0);
INSERT INTO `item_weapon` VALUES (19293,'ichi-an',9,0,0,0,0,2,1,227,46,0);
INSERT INTO `item_weapon` VALUES (19294,'ichi-an_+1',9,0,0,0,0,2,1,222,47,0);
INSERT INTO `item_weapon` VALUES (19295,'mujin_tanto',9,0,0,0,0,2,1,222,49,0);
INSERT INTO `item_weapon` VALUES (19296,'ban',9,0,0,0,0,2,1,160,37,0);
INSERT INTO `item_weapon` VALUES (19297,'kakesu',9,0,0,0,0,2,1,227,53,0);
INSERT INTO `item_weapon` VALUES (19298,'ikarigiri',9,0,0,0,0,2,1,222,58,0);
INSERT INTO `item_weapon` VALUES (19299,'aisa',9,0,0,0,0,2,1,227,53,0);
INSERT INTO `item_weapon` VALUES (19300,'aisa_+1',9,0,0,0,0,2,1,222,54,0);
INSERT INTO `item_weapon` VALUES (19301,'kawasemi',9,0,0,0,0,2,1,227,56,0);
INSERT INTO `item_weapon` VALUES (19302,'uguisu',9,0,0,0,0,2,1,190,45,0);
INSERT INTO `item_weapon` VALUES (19303,'fay_lance',8,0,0,0,0,1,1,492,90,0);
INSERT INTO `item_weapon` VALUES (19304,'sarissa',8,0,0,0,0,1,1,507,96,0);
INSERT INTO `item_weapon` VALUES (19305,'pike',8,0,0,0,0,1,1,492,28,0);
INSERT INTO `item_weapon` VALUES (19306,'lyft_lance',8,0,0,0,0,1,1,492,94,0);
INSERT INTO `item_weapon` VALUES (19307,'blunt_lance',8,0,0,0,0,1,1,492,1,0);
INSERT INTO `item_weapon` VALUES (19308,'rusty_spear',8,0,0,0,0,1,1,396,51,0);
INSERT INTO `item_weapon` VALUES (19309,'gleaming_spear',8,0,0,0,0,1,1,396,73,0);
INSERT INTO `item_weapon` VALUES (19310,'guisarme',8,0,0,0,0,1,1,492,95,0);
INSERT INTO `item_weapon` VALUES (19311,'guisarme_+1',8,0,0,0,0,1,1,478,96,0);
INSERT INTO `item_weapon` VALUES (19312,'skogul_lance',8,0,0,0,0,1,1,492,113,0);
INSERT INTO `item_weapon` VALUES (19313,'magnus_lance',8,0,0,0,0,1,1,492,85,0);
INSERT INTO `item_weapon` VALUES (19314,'quint_spear',8,0,0,0,0,1,5,396,24,0);
INSERT INTO `item_weapon` VALUES (19315,'erebuss_lance',8,0,0,0,0,1,1,480,94,0);
INSERT INTO `item_weapon` VALUES (19316,'fetter_lance',8,0,0,0,0,1,1,492,111,0);
INSERT INTO `item_weapon` VALUES (19317,'borian_spear',8,0,0,0,0,1,1,396,86,0);
INSERT INTO `item_weapon` VALUES (19318,'borian_spear_+1',8,0,0,0,0,1,1,385,87,0);
INSERT INTO `item_weapon` VALUES (19319,'mmm_fishing_rod',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (19320,'lu_sh._f._rod_+1',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (19321,'ebisu_f._rod_+1',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (19323,'mmm_minnow',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (19324,'dried_squid',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (19325,'judge_fly',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (19326,'sea_dragon_liver',48,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (19327,'pugilists',1,0,0,0,0,4,1,566,9,0);
INSERT INTO `item_weapon` VALUES (19328,'simian_fists',1,0,0,0,0,4,1,566,12,0);
INSERT INTO `item_weapon` VALUES (19329,'mantis',1,0,0,0,0,4,1,535,14,0);
INSERT INTO `item_weapon` VALUES (19330,'wargfangs',1,0,0,0,0,4,1,555,0,0);
INSERT INTO `item_weapon` VALUES (19331,'cats_claws',1,0,0,0,0,4,1,546,10,0);
INSERT INTO `item_weapon` VALUES (19332,'peeler',2,0,0,0,0,1,1,201,24,0);
INSERT INTO `item_weapon` VALUES (19333,'renegade',2,0,0,0,0,1,1,201,27,0);
INSERT INTO `item_weapon` VALUES (19334,'kartika',2,0,0,0,0,1,1,201,33,0);
INSERT INTO `item_weapon` VALUES (19335,'athame',2,0,0,0,0,1,1,190,18,0);
INSERT INTO `item_weapon` VALUES (19336,'dakini',2,0,0,0,0,1,1,195,25,0);
INSERT INTO `item_weapon` VALUES (19337,'side-sword',3,0,0,0,0,2,1,236,29,0);
INSERT INTO `item_weapon` VALUES (19338,'schiavona',3,0,0,0,0,2,1,236,32,0);
INSERT INTO `item_weapon` VALUES (19339,'nobilis',3,0,0,0,0,2,1,236,40,0);
INSERT INTO `item_weapon` VALUES (19340,'antea',3,0,0,0,0,2,1,228,23,0);
INSERT INTO `item_weapon` VALUES (19341,'soulsaber',3,0,0,0,0,2,1,240,31,0);
INSERT INTO `item_weapon` VALUES (19342,'break_blade',4,0,0,0,0,2,1,466,67,0);
INSERT INTO `item_weapon` VALUES (19343,'sunblade',4,0,0,0,0,2,1,466,70,0);
INSERT INTO `item_weapon` VALUES (19344,'albion',4,0,0,0,0,2,1,466,83,0);
INSERT INTO `item_weapon` VALUES (19345,'salamand_sword',4,0,0,0,0,2,1,456,41,0);
INSERT INTO `item_weapon` VALUES (19346,'brand_darcon',4,0,0,0,0,2,1,466,69,0);
INSERT INTO `item_weapon` VALUES (19347,'chopper',5,0,0,0,0,2,1,288,35,0);
INSERT INTO `item_weapon` VALUES (19348,'splinter',5,0,0,0,0,2,1,288,39,0);
INSERT INTO `item_weapon` VALUES (19349,'bonebiter',5,0,0,0,0,2,1,288,47,0);
INSERT INTO `item_weapon` VALUES (19350,'punisher',5,0,0,0,0,2,1,280,27,0);
INSERT INTO `item_weapon` VALUES (19351,'skeggiold',5,0,0,0,0,2,1,280,37,0);
INSERT INTO `item_weapon` VALUES (19352,'lumberjack',6,0,0,0,0,2,1,504,68,0);
INSERT INTO `item_weapon` VALUES (19353,'sagaris',6,0,0,0,0,2,1,504,75,0);
INSERT INTO `item_weapon` VALUES (19354,'bonesplitter',6,0,0,0,0,2,1,504,89,0);
INSERT INTO `item_weapon` VALUES (19355,'luchtaine',6,0,0,0,0,2,1,504,44,0);
INSERT INTO `item_weapon` VALUES (19356,'hephaestus',6,0,0,0,0,2,1,488,72,0);
INSERT INTO `item_weapon` VALUES (19357,'farmhand',7,0,0,0,0,2,1,528,75,0);
INSERT INTO `item_weapon` VALUES (19358,'stigma',7,0,0,0,0,2,1,528,79,0);
INSERT INTO `item_weapon` VALUES (19359,'ultimatum',7,0,0,0,0,2,1,528,93,0);
INSERT INTO `item_weapon` VALUES (19360,'vengeance',7,0,0,0,0,2,1,518,45,0);
INSERT INTO `item_weapon` VALUES (19361,'severance',7,0,0,0,0,2,1,528,77,0);
INSERT INTO `item_weapon` VALUES (19362,'ranseur',8,0,0,0,0,1,1,492,69,0);
INSERT INTO `item_weapon` VALUES (19363,'copperhead',8,0,0,0,0,1,1,492,73,0);
INSERT INTO `item_weapon` VALUES (19364,'oathkeeper',8,0,0,0,0,1,1,492,87,0);
INSERT INTO `item_weapon` VALUES (19365,'bradamante',8,0,0,0,0,1,1,486,44,0);
INSERT INTO `item_weapon` VALUES (19366,'stribog',8,0,0,0,0,1,1,492,71,0);
INSERT INTO `item_weapon` VALUES (19367,'kibashiri',9,0,0,0,0,2,1,227,25,0);
INSERT INTO `item_weapon` VALUES (19368,'koruri',9,0,0,0,0,2,1,227,30,0);
INSERT INTO `item_weapon` VALUES (19369,'mozu',9,0,0,0,0,2,1,227,36,0);
INSERT INTO `item_weapon` VALUES (19370,'isatu',9,0,0,0,0,2,1,222,21,0);
INSERT INTO `item_weapon` VALUES (19371,'kuina',9,0,0,0,0,2,1,227,27,0);
INSERT INTO `item_weapon` VALUES (19372,'donto',10,0,0,0,0,2,1,450,62,0);
INSERT INTO `item_weapon` VALUES (19373,'shirodachi',10,0,0,0,0,2,1,450,67,0);
INSERT INTO `item_weapon` VALUES (19374,'radennotachi',10,0,0,0,0,2,1,450,79,0);
INSERT INTO `item_weapon` VALUES (19375,'kurodachi',10,0,0,0,0,2,1,444,40,0);
INSERT INTO `item_weapon` VALUES (19376,'efunotachi',10,0,0,0,0,2,1,450,65,0);
INSERT INTO `item_weapon` VALUES (19377,'stenz',11,0,0,0,0,3,1,310,28,0);
INSERT INTO `item_weapon` VALUES (19378,'rageblow',11,0,0,0,0,3,1,310,35,0);
INSERT INTO `item_weapon` VALUES (19379,'culacula',11,0,0,0,0,3,1,310,42,0);
INSERT INTO `item_weapon` VALUES (19380,'goedendag',11,0,0,0,0,3,1,300,29,0);
INSERT INTO `item_weapon` VALUES (19381,'ingrimm',11,0,0,0,0,3,1,216,20,0);
INSERT INTO `item_weapon` VALUES (19382,'crook',12,0,0,0,0,3,1,402,35,0);
INSERT INTO `item_weapon` VALUES (19383,'shillelagh',12,0,0,0,0,3,1,402,49,0);
INSERT INTO `item_weapon` VALUES (19384,'slaine',12,0,0,0,0,3,1,402,60,0);
INSERT INTO `item_weapon` VALUES (19385,'danda',12,0,0,0,0,3,1,399,18,0);
INSERT INTO `item_weapon` VALUES (19386,'teiwaz',12,0,0,0,0,3,1,366,41,0);
INSERT INTO `item_weapon` VALUES (19387,'sparrow',25,4,0,0,0,1,1,524,50,0);
INSERT INTO `item_weapon` VALUES (19388,'kestrel',25,4,0,0,0,1,1,524,57,0);
INSERT INTO `item_weapon` VALUES (19389,'astrild',25,4,0,0,0,1,1,524,70,0);
INSERT INTO `item_weapon` VALUES (19390,'goshawk',25,4,0,0,0,1,1,512,39,0);
INSERT INTO `item_weapon` VALUES (19391,'gyrfalcon',25,4,0,0,0,1,1,540,55,0);
INSERT INTO `item_weapon` VALUES (19392,'thunderstick',26,1,0,0,0,1,1,600,25,0);
INSERT INTO `item_weapon` VALUES (19393,'blue_steel',26,1,0,0,0,1,1,600,33,0);
INSERT INTO `item_weapon` VALUES (19394,'magnatus',26,1,0,0,0,1,1,600,39,0);
INSERT INTO `item_weapon` VALUES (19395,'dragonmaw',26,1,0,0,0,1,1,590,11,0);
INSERT INTO `item_weapon` VALUES (19396,'huracan',26,1,0,0,0,1,1,600,28,0);
INSERT INTO `item_weapon` VALUES (19397,'verethragna',1,0,0,0,0,4,1,531,27,0);
INSERT INTO `item_weapon` VALUES (19398,'twashtar',2,0,0,0,0,1,1,176,42,0);
INSERT INTO `item_weapon` VALUES (19399,'almace',3,0,0,0,0,2,1,224,52,0);
INSERT INTO `item_weapon` VALUES (19400,'caladbolg',4,0,0,0,0,2,1,430,98,0);
INSERT INTO `item_weapon` VALUES (19401,'farsha',5,0,0,0,0,2,1,276,61,0);
INSERT INTO `item_weapon` VALUES (19402,'ukonvasara',6,0,0,0,0,2,1,482,109,0);
INSERT INTO `item_weapon` VALUES (19403,'redemption',7,0,0,0,0,2,1,502,113,0);
INSERT INTO `item_weapon` VALUES (19404,'rhongomiant',8,0,0,0,0,1,1,492,111,0);
INSERT INTO `item_weapon` VALUES (19405,'kannagi',9,0,0,0,0,2,1,210,47,0);
INSERT INTO `item_weapon` VALUES (19406,'masamune',10,0,0,0,0,2,1,437,97,0);
INSERT INTO `item_weapon` VALUES (19407,'gambanteinn',11,0,0,0,0,3,1,300,67,0);
INSERT INTO `item_weapon` VALUES (19408,'hvergelmir',12,0,0,0,0,3,1,390,87,0);
INSERT INTO `item_weapon` VALUES (19409,'gandiva',25,4,0,0,0,1,1,490,89,0);
INSERT INTO `item_weapon` VALUES (19410,'armageddon',26,1,0,0,0,1,1,582,58,0);
INSERT INTO `item_weapon` VALUES (19412,'revenant_fists',1,0,0,0,0,4,1,535,23,0);
INSERT INTO `item_weapon` VALUES (19413,'ursine_claws',1,0,0,0,0,4,1,566,0,0);
INSERT INTO `item_weapon` VALUES (19414,'taipan_fangs',1,0,0,0,0,4,1,541,22,0);
INSERT INTO `item_weapon` VALUES (19415,'barracudas',1,0,0,0,0,4,1,540,14,0);
INSERT INTO `item_weapon` VALUES (19416,'daka',2,0,0,0,0,1,1,201,42,0);
INSERT INTO `item_weapon` VALUES (19417,'parazonium',2,0,0,0,0,1,1,211,20,0);
INSERT INTO `item_weapon` VALUES (19418,'kila',2,0,0,0,0,1,1,190,38,0);
INSERT INTO `item_weapon` VALUES (19419,'fusetto',2,0,0,0,0,1,1,186,28,0);
INSERT INTO `item_weapon` VALUES (19420,'badelaire',3,0,0,0,0,2,1,236,51,0);
INSERT INTO `item_weapon` VALUES (19421,'khanda',3,0,0,0,0,2,1,252,25,0);
INSERT INTO `item_weapon` VALUES (19422,'shamshir',3,0,0,0,0,2,1,230,48,0);
INSERT INTO `item_weapon` VALUES (19423,'machaera',3,0,0,0,0,2,1,238,37,0);
INSERT INTO `item_weapon` VALUES (19424,'espafut',4,0,0,0,0,2,1,466,98,0);
INSERT INTO `item_weapon` VALUES (19425,'prestelame',4,0,0,0,0,2,1,480,45,0);
INSERT INTO `item_weapon` VALUES (19426,'sombrelame',4,0,0,0,0,2,1,444,90,0);
INSERT INTO `item_weapon` VALUES (19427,'kalavejs',4,0,0,0,0,2,1,456,76,0);
INSERT INTO `item_weapon` VALUES (19428,'alards_axe',5,0,0,0,0,2,1,288,60,0);
INSERT INTO `item_weapon` VALUES (19429,'richardets_axe',5,0,0,0,0,2,1,312,30,0);
INSERT INTO `item_weapon` VALUES (19430,'guichards_axe',5,0,0,0,0,2,1,276,56,0);
INSERT INTO `item_weapon` VALUES (19431,'renauds_axe',5,0,0,0,0,2,1,268,43,0);
INSERT INTO `item_weapon` VALUES (19432,'maschu',6,0,0,0,0,2,1,504,106,0);
INSERT INTO `item_weapon` VALUES (19433,'kunlun',6,0,0,0,0,2,1,514,49,0);
INSERT INTO `item_weapon` VALUES (19434,'atlas',6,0,0,0,0,2,1,482,98,0);
INSERT INTO `item_weapon` VALUES (19435,'sumeru',6,0,0,0,0,2,1,488,86,0);
INSERT INTO `item_weapon` VALUES (19436,'penitence',7,0,0,0,0,2,1,528,111,0);
INSERT INTO `item_weapon` VALUES (19437,'maleficence',7,0,0,0,0,2,1,528,51,0);
INSERT INTO `item_weapon` VALUES (19438,'absolution',7,0,0,0,0,2,1,513,105,0);
INSERT INTO `item_weapon` VALUES (19439,'reckoning',7,0,0,0,0,2,1,528,88,0);
INSERT INTO `item_weapon` VALUES (19440,'cerastes',8,0,0,0,0,1,1,492,104,0);
INSERT INTO `item_weapon` VALUES (19441,'corsesca',8,0,0,0,0,1,1,507,48,0);
INSERT INTO `item_weapon` VALUES (19442,'langdebeve',8,0,0,0,0,1,1,480,98,0);
INSERT INTO `item_weapon` VALUES (19443,'stingray',8,0,0,0,0,1,1,492,83,0);
INSERT INTO `item_weapon` VALUES (19444,'tobi',9,0,0,0,0,2,1,227,47,0);
INSERT INTO `item_weapon` VALUES (19445,'enchu',9,0,0,0,0,2,1,242,23,0);
INSERT INTO `item_weapon` VALUES (19446,'sekka',9,0,0,0,0,2,1,201,40,0);
INSERT INTO `item_weapon` VALUES (19447,'uzura',9,0,0,0,0,2,1,216,32,0);
INSERT INTO `item_weapon` VALUES (19448,'hiradennotachi',10,0,0,0,0,2,1,450,95,0);
INSERT INTO `item_weapon` VALUES (19449,'kokushitsunotachi',10,0,0,0,0,2,1,464,44,0);
INSERT INTO `item_weapon` VALUES (19450,'hyogugusarinotachi',10,0,0,0,0,2,1,437,89,0);
INSERT INTO `item_weapon` VALUES (19451,'keitonotachi',10,0,0,0,0,2,1,464,78,0);
INSERT INTO `item_weapon` VALUES (19452,'canne_de_combat',11,0,0,0,0,3,1,310,61,0);
INSERT INTO `item_weapon` VALUES (19453,'naboot',11,0,0,0,0,3,1,340,30,0);
INSERT INTO `item_weapon` VALUES (19454,'hoeroa',11,0,0,0,0,3,1,210,40,0);
INSERT INTO `item_weapon` VALUES (19455,'makhila',11,0,0,0,0,3,1,288,32,0);
INSERT INTO `item_weapon` VALUES (19456,'verethragna',1,0,0,0,0,4,1,531,32,0);
INSERT INTO `item_weapon` VALUES (19457,'twashtar',2,0,0,0,0,1,1,176,45,0);
INSERT INTO `item_weapon` VALUES (19458,'almace',3,0,0,0,0,2,1,224,57,0);
INSERT INTO `item_weapon` VALUES (19459,'caladbolg',4,0,0,0,0,2,1,430,109,0);
INSERT INTO `item_weapon` VALUES (19460,'farsha',5,0,0,0,0,2,1,276,68,0);
INSERT INTO `item_weapon` VALUES (19461,'ukonvasara',6,0,0,0,0,2,1,482,122,0);
INSERT INTO `item_weapon` VALUES (19462,'redemption',7,0,0,0,0,2,1,502,127,0);
INSERT INTO `item_weapon` VALUES (19463,'rhongomiant',8,0,0,0,0,1,1,492,125,0);
INSERT INTO `item_weapon` VALUES (19464,'kannagi',9,0,0,0,0,2,1,210,52,0);
INSERT INTO `item_weapon` VALUES (19465,'masamune',10,0,0,0,0,2,1,437,107,0);
INSERT INTO `item_weapon` VALUES (19466,'gambanteinn',11,0,0,0,0,3,1,300,74,0);
INSERT INTO `item_weapon` VALUES (19467,'hvergelmir',12,0,0,0,0,3,1,390,93,0);
INSERT INTO `item_weapon` VALUES (19468,'gandiva',25,4,0,0,0,1,1,490,95,0);
INSERT INTO `item_weapon` VALUES (19469,'armageddon',26,1,0,0,0,1,1,582,61,0);
INSERT INTO `item_weapon` VALUES (19470,'revenant_fists_+1',1,0,0,0,0,4,1,535,28,0);
INSERT INTO `item_weapon` VALUES (19471,'ursine_claws_+1',1,0,0,0,0,4,1,566,0,0);
INSERT INTO `item_weapon` VALUES (19472,'taipan_fangs_+1',1,0,0,0,0,4,1,541,26,0);
INSERT INTO `item_weapon` VALUES (19473,'barracudas_+1',1,0,0,0,0,4,1,540,23,0);
INSERT INTO `item_weapon` VALUES (19474,'daka_+1',2,0,0,0,0,1,1,201,45,0);
INSERT INTO `item_weapon` VALUES (19475,'parazonium_+1',2,0,0,0,0,1,1,211,22,0);
INSERT INTO `item_weapon` VALUES (19476,'kila_+1',2,0,0,0,0,1,1,190,41,0);
INSERT INTO `item_weapon` VALUES (19477,'fusetto_+1',2,0,0,0,0,1,1,186,38,0);
INSERT INTO `item_weapon` VALUES (19478,'badelaire_+1',3,0,0,0,0,2,1,236,56,0);
INSERT INTO `item_weapon` VALUES (19479,'khanda_+1',3,0,0,0,0,2,1,252,29,0);
INSERT INTO `item_weapon` VALUES (19480,'shamshir_+1',3,0,0,0,0,2,1,230,52,0);
INSERT INTO `item_weapon` VALUES (19481,'machaera_+1',3,0,0,0,0,2,1,238,51,0);
INSERT INTO `item_weapon` VALUES (19482,'espafut_+1',4,0,0,0,0,2,1,466,109,0);
INSERT INTO `item_weapon` VALUES (19483,'prestelame_+1',4,0,0,0,0,2,1,480,51,0);
INSERT INTO `item_weapon` VALUES (19484,'sombrelame_+1',4,0,0,0,0,2,1,444,100,0);
INSERT INTO `item_weapon` VALUES (19485,'kalavejs_+1',4,0,0,0,0,2,1,456,98,0);
INSERT INTO `item_weapon` VALUES (19486,'alards_axe_+1',5,0,0,0,0,2,1,288,66,0);
INSERT INTO `item_weapon` VALUES (19487,'richardets_axe_+1',5,0,0,0,0,2,1,312,34,0);
INSERT INTO `item_weapon` VALUES (19488,'guichards_axe_+1',5,0,0,0,0,2,1,276,61,0);
INSERT INTO `item_weapon` VALUES (19489,'renauds_axe_+1',5,0,0,0,0,2,1,268,57,0);
INSERT INTO `item_weapon` VALUES (19490,'maschu_+1',6,0,0,0,0,2,1,504,118,0);
INSERT INTO `item_weapon` VALUES (19491,'kunlun_+1',6,0,0,0,0,2,1,514,55,0);
INSERT INTO `item_weapon` VALUES (19492,'atlas_+1',6,0,0,0,0,2,1,482,108,0);
INSERT INTO `item_weapon` VALUES (19493,'sumeru_+1',6,0,0,0,0,2,1,488,104,0);
INSERT INTO `item_weapon` VALUES (19494,'penitence_+1',7,0,0,0,0,2,1,528,123,0);
INSERT INTO `item_weapon` VALUES (19495,'maleficence_+1',7,0,0,0,0,2,1,528,56,0);
INSERT INTO `item_weapon` VALUES (19496,'absolution_+1',7,0,0,0,0,2,1,513,115,0);
INSERT INTO `item_weapon` VALUES (19497,'reckoning_+1',7,0,0,0,0,2,1,528,113,0);
INSERT INTO `item_weapon` VALUES (19498,'cerastes_+1',8,0,0,0,0,1,1,492,115,0);
INSERT INTO `item_weapon` VALUES (19499,'corsesca_+1',8,0,0,0,0,1,1,507,54,0);
INSERT INTO `item_weapon` VALUES (19500,'langdebeve_+1',8,0,0,0,0,1,1,480,108,0);
INSERT INTO `item_weapon` VALUES (19501,'stingray_+1',8,0,0,0,0,1,1,492,105,0);
INSERT INTO `item_weapon` VALUES (19502,'tobi_+1',9,0,0,0,0,2,1,227,50,0);
INSERT INTO `item_weapon` VALUES (19503,'enchu_+1',9,0,0,0,0,2,1,232,25,0);
INSERT INTO `item_weapon` VALUES (19504,'sekka_+1',9,0,0,0,0,2,1,201,43,0);
INSERT INTO `item_weapon` VALUES (19505,'uzura_+1',9,0,0,0,0,2,1,216,45,0);
INSERT INTO `item_weapon` VALUES (19506,'hiradennotachi_+1',10,0,0,0,0,2,1,450,103,0);
INSERT INTO `item_weapon` VALUES (19507,'kokushitsu_+1',10,0,0,0,0,2,1,464,47,0);
INSERT INTO `item_weapon` VALUES (19508,'hyogugusari_+1',10,0,0,0,0,2,1,437,96,0);
INSERT INTO `item_weapon` VALUES (19509,'keitonotachi_+1',10,0,0,0,0,2,1,464,95,0);
INSERT INTO `item_weapon` VALUES (19510,'canne_de_cbt._+1',11,0,0,0,0,3,1,310,66,0);
INSERT INTO `item_weapon` VALUES (19511,'naboot_+1',11,0,0,0,0,3,1,340,33,0);
INSERT INTO `item_weapon` VALUES (19512,'hoeroa_+1',11,0,0,0,0,3,1,210,43,0);
INSERT INTO `item_weapon` VALUES (19513,'makhila_+1',11,0,0,0,0,3,1,288,56,0);
INSERT INTO `item_weapon` VALUES (19514,'taiaha_+1',12,0,0,0,0,3,1,402,87,0);
INSERT INTO `item_weapon` VALUES (19515,'yantok_+1',12,0,0,0,0,3,1,412,42,0);
INSERT INTO `item_weapon` VALUES (19516,'shareeravadi_+1',12,0,0,0,0,3,1,356,74,0);
INSERT INTO `item_weapon` VALUES (19517,'agnis_staff_+1',12,0,0,0,0,3,1,366,51,0);
INSERT INTO `item_weapon` VALUES (19518,'varunas_staff_+1',12,0,0,0,0,3,1,366,51,0);
INSERT INTO `item_weapon` VALUES (19519,'vayus_staff_+1',12,0,0,0,0,3,1,366,51,0);
INSERT INTO `item_weapon` VALUES (19520,'kuberas_staff_+1',12,0,0,0,0,3,1,366,51,0);
INSERT INTO `item_weapon` VALUES (19521,'indras_staff_+1',12,0,0,0,0,3,1,366,51,0);
INSERT INTO `item_weapon` VALUES (19522,'somas_staff_+1',12,0,0,0,0,3,1,366,51,0);
INSERT INTO `item_weapon` VALUES (19523,'suryas_staff_+1',12,0,0,0,0,3,1,366,51,0);
INSERT INTO `item_weapon` VALUES (19524,'yamas_staff_+1',12,0,0,0,0,3,1,366,51,0);
INSERT INTO `item_weapon` VALUES (19525,'sedikutchi_+1',12,0,0,0,0,3,1,402,79,0);
INSERT INTO `item_weapon` VALUES (19526,'harrier_+1',25,4,0,0,0,1,1,524,91,0);
INSERT INTO `item_weapon` VALUES (19527,'condor_+1',25,4,0,0,0,1,1,540,39,0);
INSERT INTO `item_weapon` VALUES (19528,'bateleur_+1',25,4,0,0,0,1,1,524,85,0);
INSERT INTO `item_weapon` VALUES (19529,'sparrowhawk_+1',25,4,0,0,0,1,1,524,82,0);
INSERT INTO `item_weapon` VALUES (19530,'bedlam_+1',26,1,0,0,0,1,1,600,54,0);
INSERT INTO `item_weapon` VALUES (19531,'spitfire_+1',26,1,0,0,0,1,1,660,17,0);
INSERT INTO `item_weapon` VALUES (19532,'mayhem_+1',26,1,0,0,0,1,1,582,48,0);
INSERT INTO `item_weapon` VALUES (19533,'anarchy_+1',26,1,0,0,0,1,1,600,49,0);
INSERT INTO `item_weapon` VALUES (19534,'verethragna',1,0,0,0,0,4,1,531,35,0);
INSERT INTO `item_weapon` VALUES (19535,'twashtar',2,0,0,0,0,1,1,176,48,0);
INSERT INTO `item_weapon` VALUES (19536,'almace',3,0,0,0,0,2,1,224,61,0);
INSERT INTO `item_weapon` VALUES (19537,'caladbolg',4,0,0,0,0,2,1,430,120,0);
INSERT INTO `item_weapon` VALUES (19538,'farsha',5,0,0,0,0,2,1,276,74,0);
INSERT INTO `item_weapon` VALUES (19539,'ukonvasara',6,0,0,0,0,2,1,482,131,0);
INSERT INTO `item_weapon` VALUES (19540,'redemption',7,0,0,0,0,2,1,502,136,0);
INSERT INTO `item_weapon` VALUES (19541,'rhongomiant',8,0,0,0,0,1,1,492,132,0);
INSERT INTO `item_weapon` VALUES (19542,'kannagi',9,0,0,0,0,2,1,210,55,0);
INSERT INTO `item_weapon` VALUES (19543,'masamune',10,0,0,0,0,2,1,437,114,0);
INSERT INTO `item_weapon` VALUES (19544,'gambanteinn',11,0,0,0,0,3,1,300,78,0);
INSERT INTO `item_weapon` VALUES (19545,'hvergelmir',12,0,0,0,0,3,1,390,98,0);
INSERT INTO `item_weapon` VALUES (19546,'gandiva',25,4,0,0,0,1,1,490,103,0);
INSERT INTO `item_weapon` VALUES (19547,'armageddon',26,1,0,0,0,1,1,582,64,0);
INSERT INTO `item_weapon` VALUES (19548,'revenant_fists_+2',1,0,0,0,0,4,1,535,31,0);
INSERT INTO `item_weapon` VALUES (19549,'ursine_claws_+2',1,0,0,0,0,4,1,566,0,0);
INSERT INTO `item_weapon` VALUES (19550,'taipan_fangs_+2',1,0,0,0,0,4,1,541,29,0);
INSERT INTO `item_weapon` VALUES (19551,'barracudas_+2',1,0,0,0,0,4,1,540,23,0);
INSERT INTO `item_weapon` VALUES (19552,'daka_+2',2,0,0,0,0,1,1,201,47,0);
INSERT INTO `item_weapon` VALUES (19553,'parazonium_+2',2,0,0,0,0,1,1,211,22,0);
INSERT INTO `item_weapon` VALUES (19554,'kila_+2',2,0,0,0,0,1,1,190,43,0);
INSERT INTO `item_weapon` VALUES (19555,'fusetto_+2',2,0,0,0,0,1,1,186,38,0);
INSERT INTO `item_weapon` VALUES (19556,'badelaire_+2',3,0,0,0,0,2,1,236,58,0);
INSERT INTO `item_weapon` VALUES (19557,'khanda_+2',3,0,0,0,0,2,1,252,29,0);
INSERT INTO `item_weapon` VALUES (19558,'shamshir_+2',3,0,0,0,0,2,1,230,54,0);
INSERT INTO `item_weapon` VALUES (19559,'machaera_+2',3,0,0,0,0,2,1,238,51,0);
INSERT INTO `item_weapon` VALUES (19560,'espafut_+2',4,0,0,0,0,2,1,466,118,0);
INSERT INTO `item_weapon` VALUES (19561,'prestelame_+2',4,0,0,0,0,2,1,480,51,0);
INSERT INTO `item_weapon` VALUES (19562,'sombrelame_+2',4,0,0,0,0,2,1,444,110,0);
INSERT INTO `item_weapon` VALUES (19563,'kalavejs_+2',4,0,0,0,0,2,1,456,98,0);
INSERT INTO `item_weapon` VALUES (19564,'alards_axe_+2',5,0,0,0,0,2,1,288,69,0);
INSERT INTO `item_weapon` VALUES (19565,'richard._axe_+2',5,0,0,0,0,2,1,312,34,0);
INSERT INTO `item_weapon` VALUES (19566,'guichards_axe_+2',5,0,0,0,0,2,1,276,64,0);
INSERT INTO `item_weapon` VALUES (19567,'renauds_axe_+2',5,0,0,0,0,2,1,268,57,0);
INSERT INTO `item_weapon` VALUES (19568,'maschu_+2',6,0,0,0,0,2,1,504,126,0);
INSERT INTO `item_weapon` VALUES (19569,'kunlun_+2',6,0,0,0,0,2,1,514,55,0);
INSERT INTO `item_weapon` VALUES (19570,'atlas_+2',6,0,0,0,0,2,1,482,117,0);
INSERT INTO `item_weapon` VALUES (19571,'sumeru_+2',6,0,0,0,0,2,1,488,104,0);
INSERT INTO `item_weapon` VALUES (19572,'penitence_+2',7,0,0,0,0,2,1,528,133,0);
INSERT INTO `item_weapon` VALUES (19573,'maleficence_+2',7,0,0,0,0,2,1,528,56,0);
INSERT INTO `item_weapon` VALUES (19574,'absolution_+2',7,0,0,0,0,2,1,513,125,0);
INSERT INTO `item_weapon` VALUES (19575,'reckoning_+2',7,0,0,0,0,2,1,528,113,0);
INSERT INTO `item_weapon` VALUES (19576,'cerastes_+2',8,0,0,0,0,1,1,492,123,0);
INSERT INTO `item_weapon` VALUES (19577,'corsesca_+2',8,0,0,0,0,1,1,507,54,0);
INSERT INTO `item_weapon` VALUES (19578,'langdebeve_+2',8,0,0,0,0,1,1,480,116,0);
INSERT INTO `item_weapon` VALUES (19579,'stingray_+2',8,0,0,0,0,1,1,492,105,0);
INSERT INTO `item_weapon` VALUES (19580,'tobi_+2',9,0,0,0,0,2,1,227,53,0);
INSERT INTO `item_weapon` VALUES (19581,'enchu_+2',9,0,0,0,0,2,1,232,25,0);
INSERT INTO `item_weapon` VALUES (19582,'sekka_+2',9,0,0,0,0,2,1,201,46,0);
INSERT INTO `item_weapon` VALUES (19583,'uzura_+2',9,0,0,0,0,2,1,216,45,0);
INSERT INTO `item_weapon` VALUES (19584,'hiradennotachi_+2',10,0,0,0,0,2,1,450,108,0);
INSERT INTO `item_weapon` VALUES (19585,'kokushitsu_+2',10,0,0,0,0,2,1,464,47,0);
INSERT INTO `item_weapon` VALUES (19586,'hyogugusari_+2',10,0,0,0,0,2,1,437,102,0);
INSERT INTO `item_weapon` VALUES (19587,'keitonotachi_+2',10,0,0,0,0,2,1,464,95,0);
INSERT INTO `item_weapon` VALUES (19588,'canne_de_cbt._+2',11,0,0,0,0,3,1,310,71,0);
INSERT INTO `item_weapon` VALUES (19589,'naboot_+2',11,0,0,0,0,3,1,340,33,0);
INSERT INTO `item_weapon` VALUES (19590,'hoeroa_+2',11,0,0,0,0,3,1,210,47,0);
INSERT INTO `item_weapon` VALUES (19591,'makhila_+2',11,0,0,0,0,3,1,288,56,0);
INSERT INTO `item_weapon` VALUES (19592,'taiaha_+2',12,0,0,0,0,3,1,402,93,0);
INSERT INTO `item_weapon` VALUES (19593,'yantok_+2',12,0,0,0,0,3,1,412,42,0);
INSERT INTO `item_weapon` VALUES (19594,'shareeravadi_+2',12,0,0,0,0,3,1,356,80,0);
INSERT INTO `item_weapon` VALUES (19595,'agnis_staff_+2',12,0,0,0,0,3,1,366,52,0);
INSERT INTO `item_weapon` VALUES (19596,'varunas_staff_+2',12,0,0,0,0,3,1,366,52,0);
INSERT INTO `item_weapon` VALUES (19597,'vayus_staff_+2',12,0,0,0,0,3,1,366,52,0);
INSERT INTO `item_weapon` VALUES (19598,'kuberas_staff_+2',12,0,0,0,0,3,1,366,52,0);
INSERT INTO `item_weapon` VALUES (19599,'indras_staff_+2',12,0,0,0,0,3,1,366,52,0);
INSERT INTO `item_weapon` VALUES (19600,'somas_staff_+2',12,0,0,0,0,3,1,366,52,0);
INSERT INTO `item_weapon` VALUES (19601,'suryas_staff_+2',12,0,0,0,0,3,1,366,52,0);
INSERT INTO `item_weapon` VALUES (19602,'yamas_staff_+2',12,0,0,0,0,3,1,366,52,0);
INSERT INTO `item_weapon` VALUES (19603,'sedikutchi_+2',12,0,0,0,0,3,1,402,79,0);
INSERT INTO `item_weapon` VALUES (19604,'harrier_+2',25,4,0,0,0,1,1,524,100,0);
INSERT INTO `item_weapon` VALUES (19605,'condor_+2',25,4,0,0,0,1,1,540,39,0);
INSERT INTO `item_weapon` VALUES (19606,'bateleur_+2',25,4,0,0,0,1,1,524,96,0);
INSERT INTO `item_weapon` VALUES (19607,'sparrowhawk_+2',25,4,0,0,0,1,1,524,82,0);
INSERT INTO `item_weapon` VALUES (19608,'bedlam_+2',26,1,0,0,0,1,1,600,57,0);
INSERT INTO `item_weapon` VALUES (19609,'spitfire_+2',26,1,0,0,0,1,1,660,17,0);
INSERT INTO `item_weapon` VALUES (19610,'mayhem_+2',26,1,0,0,0,1,1,582,51,0);
INSERT INTO `item_weapon` VALUES (19611,'anarchy_+2',26,1,0,0,0,1,1,600,49,0);
INSERT INTO `item_weapon` VALUES (19612,'conqueror',6,0,0,0,0,2,1,504,129,0);
INSERT INTO `item_weapon` VALUES (19613,'glanzfaust',1,0,0,0,0,4,1,576,42,0);
INSERT INTO `item_weapon` VALUES (19614,'yagrush',11,0,0,0,0,3,1,267,63,0);
INSERT INTO `item_weapon` VALUES (19615,'laevateinn',12,0,0,0,0,3,1,402,90,0);
INSERT INTO `item_weapon` VALUES (19616,'murgleis',3,0,0,0,0,2,1,224,56,0);
INSERT INTO `item_weapon` VALUES (19617,'vajra',2,0,0,0,0,1,1,200,47,0);
INSERT INTO `item_weapon` VALUES (19618,'burtgang',3,0,0,0,0,2,1,264,64,0);
INSERT INTO `item_weapon` VALUES (19619,'liberator',7,0,0,0,0,2,1,528,133,0);
INSERT INTO `item_weapon` VALUES (19620,'aymur',5,0,0,0,0,2,1,312,77,0);
INSERT INTO `item_weapon` VALUES (19621,'carnwenhan',2,0,0,0,0,1,1,186,42,0);
INSERT INTO `item_weapon` VALUES (19622,'gastraphetes',26,0,0,0,0,1,1,432,67,0);
INSERT INTO `item_weapon` VALUES (19623,'kogarasumaru',10,0,0,0,0,2,1,450,111,0);
INSERT INTO `item_weapon` VALUES (19624,'nagi',9,0,0,0,0,2,1,227,54,0);
INSERT INTO `item_weapon` VALUES (19625,'ryunohige',8,0,0,0,0,1,1,492,125,0);
INSERT INTO `item_weapon` VALUES (19626,'nirvana',12,0,0,0,0,3,1,402,90,0);
INSERT INTO `item_weapon` VALUES (19627,'tizona',3,0,0,0,0,2,1,236,57,0);
INSERT INTO `item_weapon` VALUES (19628,'death_penalty',26,1,0,0,0,1,1,480,54,0);
INSERT INTO `item_weapon` VALUES (19629,'kenkonken',1,0,0,0,0,4,1,529,35,0);
INSERT INTO `item_weapon` VALUES (19630,'terpsichore',2,0,0,0,0,1,1,205,47,0);
INSERT INTO `item_weapon` VALUES (19631,'tupsimati',12,0,0,0,0,3,1,402,90,0);
INSERT INTO `item_weapon` VALUES (19632,'verethragna',1,0,0,0,0,4,1,531,39,0);
INSERT INTO `item_weapon` VALUES (19633,'twashtar',2,0,0,0,0,1,1,176,52,0);
INSERT INTO `item_weapon` VALUES (19634,'almace',3,0,0,0,0,2,1,224,66,0);
INSERT INTO `item_weapon` VALUES (19635,'caladbolg',4,0,0,0,0,2,1,430,132,0);
INSERT INTO `item_weapon` VALUES (19636,'farsha',5,0,0,0,0,2,1,276,80,0);
INSERT INTO `item_weapon` VALUES (19637,'ukonvasara',6,0,0,0,0,2,1,482,144,0);
INSERT INTO `item_weapon` VALUES (19638,'redemption',7,0,0,0,0,2,1,502,150,0);
INSERT INTO `item_weapon` VALUES (19639,'rhongomiant',8,0,0,0,0,1,1,492,146,0);
INSERT INTO `item_weapon` VALUES (19640,'kannagi',9,0,0,0,0,2,1,210,59,0);
INSERT INTO `item_weapon` VALUES (19641,'masamune',10,0,0,0,0,2,1,437,123,0);
INSERT INTO `item_weapon` VALUES (19642,'gambanteinn',11,0,0,0,0,3,1,300,84,0);
INSERT INTO `item_weapon` VALUES (19643,'hvergelmir',12,0,0,0,0,3,1,390,105,0);
INSERT INTO `item_weapon` VALUES (19644,'gandiva',25,4,0,0,0,1,1,490,110,0);
INSERT INTO `item_weapon` VALUES (19645,'armageddon',26,1,0,0,0,1,1,582,70,0);
INSERT INTO `item_weapon` VALUES (19646,'revenant_fists_+3',1,0,0,0,0,4,1,535,34,0);
INSERT INTO `item_weapon` VALUES (19647,'ursine_claws_+3',1,0,0,0,0,4,1,566,1,0);
INSERT INTO `item_weapon` VALUES (19648,'taipan_fangs_+3',1,0,0,0,0,4,1,541,32,0);
INSERT INTO `item_weapon` VALUES (19649,'barracudas_+3',1,0,0,0,0,4,1,540,24,0);
INSERT INTO `item_weapon` VALUES (19650,'daka_+3',2,0,0,0,0,1,1,201,49,0);
INSERT INTO `item_weapon` VALUES (19651,'parazonium_+3',2,0,0,0,0,1,1,211,23,0);
INSERT INTO `item_weapon` VALUES (19652,'kila_+3',2,0,0,0,0,1,1,190,45,0);
INSERT INTO `item_weapon` VALUES (19653,'fusetto_+3',2,0,0,0,0,1,1,186,40,0);
INSERT INTO `item_weapon` VALUES (19654,'badelaire_+3',3,0,0,0,0,2,1,236,61,0);
INSERT INTO `item_weapon` VALUES (19655,'khanda_+3',3,0,0,0,0,2,1,252,30,0);
INSERT INTO `item_weapon` VALUES (19656,'shamshir_+3',3,0,0,0,0,2,1,230,57,0);
INSERT INTO `item_weapon` VALUES (19657,'machaera_+3',3,0,0,0,0,2,1,238,53,0);
INSERT INTO `item_weapon` VALUES (19658,'espafut_+3',4,0,0,0,0,2,1,466,125,0);
INSERT INTO `item_weapon` VALUES (19659,'prestelame_+3',4,0,0,0,0,2,1,480,53,0);
INSERT INTO `item_weapon` VALUES (19660,'sombrelame_+3',4,0,0,0,0,2,1,444,116,0);
INSERT INTO `item_weapon` VALUES (19661,'kalavejs_+3',4,0,0,0,0,2,1,456,103,0);
INSERT INTO `item_weapon` VALUES (19662,'alards_axe_+3',5,0,0,0,0,2,1,288,74,0);
INSERT INTO `item_weapon` VALUES (19663,'richard._axe_+3',5,0,0,0,0,2,1,312,35,0);
INSERT INTO `item_weapon` VALUES (19664,'guichards_axe_+3',5,0,0,0,0,2,1,276,69,0);
INSERT INTO `item_weapon` VALUES (19665,'renauds_axe_+3',5,0,0,0,0,2,1,268,61,0);
INSERT INTO `item_weapon` VALUES (19666,'maschu_+3',6,0,0,0,0,2,1,504,134,0);
INSERT INTO `item_weapon` VALUES (19667,'kunlun_+3',6,0,0,0,0,2,1,514,58,0);
INSERT INTO `item_weapon` VALUES (19668,'atlas_+3',6,0,0,0,0,2,1,482,124,0);
INSERT INTO `item_weapon` VALUES (19669,'sumeru_+3',6,0,0,0,0,2,1,488,110,0);
INSERT INTO `item_weapon` VALUES (19670,'penitence_+3',7,0,0,0,0,2,1,528,141,0);
INSERT INTO `item_weapon` VALUES (19671,'maleficence_+3',7,0,0,0,0,2,1,528,59,0);
INSERT INTO `item_weapon` VALUES (19672,'absolution_+3',7,0,0,0,0,2,1,513,132,0);
INSERT INTO `item_weapon` VALUES (19673,'reckoning_+3',7,0,0,0,0,2,1,528,119,0);
INSERT INTO `item_weapon` VALUES (19674,'cerastes_+3',8,0,0,0,0,1,1,492,130,0);
INSERT INTO `item_weapon` VALUES (19675,'corsesca_+3',8,0,0,0,0,1,1,507,57,0);
INSERT INTO `item_weapon` VALUES (19676,'langdebeve_+3',8,0,0,0,0,1,1,480,123,0);
INSERT INTO `item_weapon` VALUES (19677,'stingray_+3',8,0,0,0,0,1,1,492,111,0);
INSERT INTO `item_weapon` VALUES (19678,'tobi_+3',9,0,0,0,0,2,1,227,55,0);
INSERT INTO `item_weapon` VALUES (19679,'enchu_+3',9,0,0,0,0,2,1,232,26,0);
INSERT INTO `item_weapon` VALUES (19680,'sekka_+3',9,0,0,0,0,2,1,201,48,0);
INSERT INTO `item_weapon` VALUES (19681,'uzura_+3',9,0,0,0,0,2,1,216,47,0);
INSERT INTO `item_weapon` VALUES (19682,'hiradennotachi_+3',10,0,0,0,0,2,1,450,116,0);
INSERT INTO `item_weapon` VALUES (19683,'kokushitsu_+3',10,0,0,0,0,2,1,464,49,0);
INSERT INTO `item_weapon` VALUES (19684,'hyogugusari_+3',10,0,0,0,0,2,1,437,109,0);
INSERT INTO `item_weapon` VALUES (19685,'keitonotachi_+3',10,0,0,0,0,2,1,464,100,0);
INSERT INTO `item_weapon` VALUES (19686,'canne_de_cbt._+3',11,0,0,0,0,3,1,310,76,0);
INSERT INTO `item_weapon` VALUES (19687,'naboot_+3',11,0,0,0,0,3,1,340,35,0);
INSERT INTO `item_weapon` VALUES (19688,'hoeroa_+3',11,0,0,0,0,3,1,210,50,0);
INSERT INTO `item_weapon` VALUES (19689,'makhila_+3',11,0,0,0,0,3,1,288,59,0);
INSERT INTO `item_weapon` VALUES (19690,'taiaha_+3',12,0,0,0,0,3,1,402,99,0);
INSERT INTO `item_weapon` VALUES (19691,'yantok_+3',12,0,0,0,0,3,1,412,44,0);
INSERT INTO `item_weapon` VALUES (19692,'shareeravadi_+3',12,0,0,0,0,3,1,356,85,0);
INSERT INTO `item_weapon` VALUES (19693,'agnis_staff_+3',12,0,0,0,0,3,1,366,55,0);
INSERT INTO `item_weapon` VALUES (19694,'varunas_staff_+3',12,0,0,0,0,3,1,366,55,0);
INSERT INTO `item_weapon` VALUES (19695,'vayus_staff_+3',12,0,0,0,0,3,1,366,55,0);
INSERT INTO `item_weapon` VALUES (19696,'kuberas_staff_+3',12,0,0,0,0,3,1,366,55,0);
INSERT INTO `item_weapon` VALUES (19697,'indras_staff_+3',12,0,0,0,0,3,1,366,55,0);
INSERT INTO `item_weapon` VALUES (19698,'somas_staff_+3',12,0,0,0,0,3,1,366,55,0);
INSERT INTO `item_weapon` VALUES (19699,'suryas_staff_+3',12,0,0,0,0,3,1,366,55,0);
INSERT INTO `item_weapon` VALUES (19700,'yamas_staff_+3',12,0,0,0,0,3,1,366,55,0);
INSERT INTO `item_weapon` VALUES (19701,'sedikutchi_+3',12,0,0,0,0,3,1,402,83,0);
INSERT INTO `item_weapon` VALUES (19702,'harrier_+3',25,4,0,0,0,1,1,524,108,0);
INSERT INTO `item_weapon` VALUES (19703,'condor_+3',25,4,0,0,0,1,1,540,42,0);
INSERT INTO `item_weapon` VALUES (19704,'bateleur_+3',25,4,0,0,0,1,1,524,104,0);
INSERT INTO `item_weapon` VALUES (19705,'sparrowhawk_+3',25,4,0,0,0,1,1,524,88,0);
INSERT INTO `item_weapon` VALUES (19706,'bedlam_+3',26,1,0,0,0,1,1,600,60,0);
INSERT INTO `item_weapon` VALUES (19707,'spitfire_+3',26,1,0,0,0,1,1,660,19,0);
INSERT INTO `item_weapon` VALUES (19708,'mayhem_+3',26,1,0,0,0,1,1,582,54,0);
INSERT INTO `item_weapon` VALUES (19709,'anarchy_+3',26,1,0,0,0,1,1,600,51,0);
INSERT INTO `item_weapon` VALUES (19710,'conqueror',6,0,0,0,0,2,1,504,142,0);
INSERT INTO `item_weapon` VALUES (19711,'glanzfaust',1,0,0,0,0,4,1,576,47,0);
INSERT INTO `item_weapon` VALUES (19712,'yagrush',11,0,0,0,0,3,1,267,69,0);
INSERT INTO `item_weapon` VALUES (19713,'laevateinn',12,0,0,0,0,3,1,402,97,0);
INSERT INTO `item_weapon` VALUES (19714,'murgleis',3,0,0,0,0,2,1,224,61,0);
INSERT INTO `item_weapon` VALUES (19715,'vajra',2,0,0,0,0,1,1,200,51,0);
INSERT INTO `item_weapon` VALUES (19716,'burtgang',3,0,0,0,0,2,1,264,69,0);
INSERT INTO `item_weapon` VALUES (19717,'liberator',7,0,0,0,0,2,1,528,149,0);
INSERT INTO `item_weapon` VALUES (19718,'aymur',5,0,0,0,0,2,1,312,83,0);
INSERT INTO `item_weapon` VALUES (19719,'carnwenhan',2,0,0,0,0,1,1,186,46,0);
INSERT INTO `item_weapon` VALUES (19720,'gastraphetes',26,0,0,0,0,1,1,432,73,0);
INSERT INTO `item_weapon` VALUES (19721,'kogarasumaru',10,0,0,0,0,2,1,450,120,0);
INSERT INTO `item_weapon` VALUES (19722,'nagi',9,0,0,0,0,2,1,227,58,0);
INSERT INTO `item_weapon` VALUES (19723,'ryunohige',8,0,0,0,0,1,1,492,139,0);
INSERT INTO `item_weapon` VALUES (19724,'nirvana',12,0,0,0,0,3,1,402,97,0);
INSERT INTO `item_weapon` VALUES (19725,'tizona',3,0,0,0,0,2,1,236,62,0);
INSERT INTO `item_weapon` VALUES (19726,'death_penalty',26,1,0,0,0,1,1,480,59,0);
INSERT INTO `item_weapon` VALUES (19727,'kenkonken',1,0,0,0,0,4,1,529,39,0);
INSERT INTO `item_weapon` VALUES (19728,'terpsichore',2,0,0,0,0,1,1,205,51,0);
INSERT INTO `item_weapon` VALUES (19729,'tupsimati',12,0,0,0,0,3,1,402,97,0);
INSERT INTO `item_weapon` VALUES (19730,'vision_bow',25,4,0,0,0,1,1,524,97,0);
INSERT INTO `item_weapon` VALUES (19731,'suppressor_gun',26,1,0,0,0,1,1,582,51,0);
INSERT INTO `item_weapon` VALUES (19732,'miramar_gun',26,1,0,0,0,1,1,582,48,0);
INSERT INTO `item_weapon` VALUES (19733,'beursault_bow',25,4,0,0,0,1,1,600,89,0);
INSERT INTO `item_weapon` VALUES (19734,'beursault_bow_+1',25,4,0,0,0,1,1,582,90,0);
INSERT INTO `item_weapon` VALUES (19735,'cecchinos_fucile',26,1,0,0,0,1,1,600,46,0);
INSERT INTO `item_weapon` VALUES (19736,'cecchin._fucile_+1',26,1,0,0,0,1,1,582,47,0);
INSERT INTO `item_weapon` VALUES (19737,'percept_bow',25,4,0,0,0,1,1,540,93,0);
INSERT INTO `item_weapon` VALUES (19738,'aifes_bow',25,4,0,0,0,1,1,540,106,0);
INSERT INTO `item_weapon` VALUES (19739,'moros_crossbow',26,0,0,0,0,1,1,432,68,0);
INSERT INTO `item_weapon` VALUES (19740,'stoertebeker',26,1,0,0,0,1,1,480,55,0);
INSERT INTO `item_weapon` VALUES (19741,'handgonne',26,1,0,0,0,1,1,600,47,0);
INSERT INTO `item_weapon` VALUES (19742,'handgonne_+1',26,1,0,0,0,1,1,582,48,0);
INSERT INTO `item_weapon` VALUES (19743,'opprimo',26,1,0,0,0,1,1,600,56,0);
INSERT INTO `item_weapon` VALUES (19744,'opprimo_+1',26,1,0,0,0,1,1,582,57,0);
INSERT INTO `item_weapon` VALUES (19746,'spharai',1,0,0,0,0,4,1,566,52,0);
INSERT INTO `item_weapon` VALUES (19747,'mandau',2,0,0,0,0,1,1,176,55,0);
INSERT INTO `item_weapon` VALUES (19748,'excalibur',3,0,0,0,0,2,1,233,73,0);
INSERT INTO `item_weapon` VALUES (19749,'ragnarok',4,0,0,0,0,2,1,431,143,0);
INSERT INTO `item_weapon` VALUES (19750,'guttler',5,0,0,0,0,2,1,280,88,0);
INSERT INTO `item_weapon` VALUES (19751,'bravura',6,0,0,0,0,2,1,488,158,0);
INSERT INTO `item_weapon` VALUES (19752,'gungnir',8,0,0,0,0,1,1,492,159,0);
INSERT INTO `item_weapon` VALUES (19753,'apocalypse',7,0,0,0,0,2,1,513,167,0);
INSERT INTO `item_weapon` VALUES (19754,'kikoku',9,0,0,0,0,2,1,210,64,0);
INSERT INTO `item_weapon` VALUES (19755,'amanomurakumo',10,0,0,0,0,2,1,437,132,0);
INSERT INTO `item_weapon` VALUES (19756,'mjollnir',11,0,0,0,0,3,1,308,93,0);
INSERT INTO `item_weapon` VALUES (19757,'claustrum',12,0,0,0,0,3,1,390,113,0);
INSERT INTO `item_weapon` VALUES (19758,'annihilator',26,1,0,0,0,1,1,582,76,0);
INSERT INTO `item_weapon` VALUES (19759,'yoichinoyumi',25,0,0,0,0,1,1,524,126,0);
INSERT INTO `item_weapon` VALUES (19760,'anger_bomblet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19761,'impatiens',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19762,'oneiros_tathlum',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19763,'oneiros_cluster',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19764,'demonry_core',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19765,'demonry_stone',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19766,'fracas_grenade',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19767,'oneiros_pebble',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19768,'egoists_tathlum',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19769,'mantis_eye',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19770,'aliyat_chakram',27,0,0,0,0,1,1,286,35,0);
INSERT INTO `item_weapon` VALUES (19771,'strobilus',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19772,'esper_stone',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19773,'hagneia_stone',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19774,'angha_gem',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19775,'memoria_sachet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19776,'mogratuity',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19777,'ombre_tathlum',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19778,'hasty_pinion',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19779,'potestas_bomblet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19780,'mana_ampulla',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19781,'eluders_sachet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19782,'iron_gobbet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (19783,'iga_shuriken',27,3,0,0,0,1,1,192,80,0);
INSERT INTO `item_weapon` VALUES (19784,'lanner_bow',25,0,0,0,0,1,1,270,40,0);
INSERT INTO `item_weapon` VALUES (19785,'lanner_bow_+1',25,0,0,0,0,1,1,261,41,0);
INSERT INTO `item_weapon` VALUES (19786,'nurigomeyumi',25,4,0,0,0,1,1,600,95,0);
INSERT INTO `item_weapon` VALUES (19787,'nurigomeyumi_+1',25,4,0,0,0,1,1,582,96,0);
INSERT INTO `item_weapon` VALUES (19788,'gorkhali_kukri',2,0,0,0,0,1,1,200,44,0);
INSERT INTO `item_weapon` VALUES (19789,'mahakalis_kukri',2,0,0,0,0,1,1,194,45,0);
INSERT INTO `item_weapon` VALUES (19790,'oneiros_lance',8,0,0,0,0,1,1,492,114,0);
INSERT INTO `item_weapon` VALUES (19791,'draca_couse',8,0,0,0,0,1,1,480,112,0);
INSERT INTO `item_weapon` VALUES (19792,'drachenstich',8,0,0,0,0,1,1,492,128,0);
INSERT INTO `item_weapon` VALUES (19793,'patientia_lance',8,0,0,0,0,1,1,492,129,0);
INSERT INTO `item_weapon` VALUES (19794,'delphinius',8,0,0,0,0,1,1,478,134,0);
INSERT INTO `item_weapon` VALUES (19795,'ereptor_lance',8,0,0,0,0,1,1,480,130,0);
INSERT INTO `item_weapon` VALUES (19796,'rosschinder',8,0,0,0,0,1,1,396,95,0);
INSERT INTO `item_weapon` VALUES (19797,'rosschinder_+1',8,0,0,0,0,1,1,385,96,0);
INSERT INTO `item_weapon` VALUES (19798,'drakaina_lance',8,0,0,0,0,1,1,492,131,0);
INSERT INTO `item_weapon` VALUES (19799,'herjas_fork',8,0,0,0,0,1,1,492,141,0);
INSERT INTO `item_weapon` VALUES (19800,'gargouille_arrow',25,0,0,0,0,1,1,90,51,0);
INSERT INTO `item_weapon` VALUES (19801,'adaman_bolt',26,0,0,0,0,1,1,192,81,0);
INSERT INTO `item_weapon` VALUES (19802,'orichalc._bullet',26,1,0,0,0,1,1,240,89,0);
INSERT INTO `item_weapon` VALUES (19803,'adaman_bullet',26,1,0,0,0,1,1,240,127,0);
INSERT INTO `item_weapon` VALUES (19805,'verethragna',1,0,0,0,0,4,1,531,42,0);
INSERT INTO `item_weapon` VALUES (19806,'twashtar',2,0,0,0,0,1,1,176,55,0);
INSERT INTO `item_weapon` VALUES (19807,'almace',3,0,0,0,0,2,1,224,70,0);
INSERT INTO `item_weapon` VALUES (19808,'caladbolg',4,0,0,0,0,2,1,430,142,0);
INSERT INTO `item_weapon` VALUES (19809,'farsha',5,0,0,0,0,2,1,276,86,0);
INSERT INTO `item_weapon` VALUES (19810,'ukonvasara',6,0,0,0,0,2,1,482,156,0);
INSERT INTO `item_weapon` VALUES (19811,'redemption',7,0,0,0,0,2,1,502,163,0);
INSERT INTO `item_weapon` VALUES (19812,'rhongomiant',8,0,0,0,0,1,1,492,159,0);
INSERT INTO `item_weapon` VALUES (19813,'kannagi',9,0,0,0,0,2,1,210,64,0);
INSERT INTO `item_weapon` VALUES (19814,'masamune',10,0,0,0,0,2,1,437,132,0);
INSERT INTO `item_weapon` VALUES (19815,'gambanteinn',11,0,0,0,0,3,1,300,90,0);
INSERT INTO `item_weapon` VALUES (19816,'hvergelmir',12,0,0,0,0,3,1,390,113,0);
INSERT INTO `item_weapon` VALUES (19817,'gandiva',25,4,0,0,0,1,1,490,117,0);
INSERT INTO `item_weapon` VALUES (19818,'armageddon',26,1,0,0,0,1,1,582,76,0);
INSERT INTO `item_weapon` VALUES (19819,'conqueror',6,0,0,0,0,2,1,504,154,0);
INSERT INTO `item_weapon` VALUES (19820,'glanzfaust',1,0,0,0,0,4,1,576,51,0);
INSERT INTO `item_weapon` VALUES (19821,'yagrush',11,0,0,0,0,3,1,267,74,0);
INSERT INTO `item_weapon` VALUES (19822,'laevateinn',12,0,0,0,0,3,1,402,104,0);
INSERT INTO `item_weapon` VALUES (19823,'murgleis',3,0,0,0,0,2,1,224,65,0);
INSERT INTO `item_weapon` VALUES (19824,'vajra',2,0,0,0,0,1,1,200,53,0);
INSERT INTO `item_weapon` VALUES (19825,'burtgang',3,0,0,0,0,2,1,264,73,0);
INSERT INTO `item_weapon` VALUES (19826,'liberator',7,0,0,0,0,2,1,528,162,0);
INSERT INTO `item_weapon` VALUES (19827,'aymur',5,0,0,0,0,2,1,312,89,0);
INSERT INTO `item_weapon` VALUES (19828,'carnwenhan',2,0,0,0,0,1,1,186,48,0);
INSERT INTO `item_weapon` VALUES (19829,'gastraphetes',26,0,0,0,0,1,1,432,80,0);
INSERT INTO `item_weapon` VALUES (19830,'kogarasumaru',10,0,0,0,0,2,1,450,128,0);
INSERT INTO `item_weapon` VALUES (19831,'nagi',9,0,0,0,0,2,1,227,62,0);
INSERT INTO `item_weapon` VALUES (19832,'ryunohige',8,0,0,0,0,1,1,492,151,0);
INSERT INTO `item_weapon` VALUES (19833,'nirvana',12,0,0,0,0,3,1,402,104,0);
INSERT INTO `item_weapon` VALUES (19834,'tizona',3,0,0,0,0,2,1,236,66,0);
INSERT INTO `item_weapon` VALUES (19835,'death_penalty',26,1,0,0,0,1,1,480,64,0);
INSERT INTO `item_weapon` VALUES (19836,'kenkonken',1,0,0,0,0,4,1,529,41,0);
INSERT INTO `item_weapon` VALUES (19837,'terpsichore',2,0,0,0,0,1,1,205,53,0);
INSERT INTO `item_weapon` VALUES (19838,'tupsimati',12,0,0,0,0,3,1,402,104,0);
INSERT INTO `item_weapon` VALUES (19839,'spharai',1,0,0,0,0,4,1,566,52,0);
INSERT INTO `item_weapon` VALUES (19840,'mandau',2,0,0,0,0,1,1,176,55,0);
INSERT INTO `item_weapon` VALUES (19841,'excalibur',3,0,0,0,0,2,1,233,73,0);
INSERT INTO `item_weapon` VALUES (19842,'ragnarok',4,0,0,0,0,2,1,431,143,0);
INSERT INTO `item_weapon` VALUES (19843,'guttler',5,0,0,0,0,2,1,280,88,0);
INSERT INTO `item_weapon` VALUES (19844,'bravura',6,0,0,0,0,2,1,488,158,0);
INSERT INTO `item_weapon` VALUES (19845,'gungnir',8,0,0,0,0,1,1,492,159,0);
INSERT INTO `item_weapon` VALUES (19846,'apocalypse',7,0,0,0,0,2,1,513,167,0);
INSERT INTO `item_weapon` VALUES (19847,'kikoku',9,0,0,0,0,2,1,210,64,0);
INSERT INTO `item_weapon` VALUES (19848,'amanomurakumo',10,0,0,0,0,2,1,437,132,0);
INSERT INTO `item_weapon` VALUES (19849,'mjollnir',11,0,0,0,0,3,1,308,93,0);
INSERT INTO `item_weapon` VALUES (19850,'claustrum',12,0,0,0,0,3,1,390,113,0);
INSERT INTO `item_weapon` VALUES (19851,'annihilator',26,1,0,0,0,1,1,582,76,0);
INSERT INTO `item_weapon` VALUES (19852,'yoichinoyumi',25,4,0,0,0,1,1,524,126,0);
INSERT INTO `item_weapon` VALUES (19853,'verethragna',1,0,0,0,0,4,1,531,42,0);
INSERT INTO `item_weapon` VALUES (19854,'twashtar',2,0,0,0,0,1,1,176,55,0);
INSERT INTO `item_weapon` VALUES (19855,'almace',3,0,0,0,0,2,1,224,70,0);
INSERT INTO `item_weapon` VALUES (19856,'caladbolg',4,0,0,0,0,2,1,430,142,0);
INSERT INTO `item_weapon` VALUES (19857,'farsha',5,0,0,0,0,2,1,276,86,0);
INSERT INTO `item_weapon` VALUES (19858,'ukonvasara',6,0,0,0,0,2,1,482,156,0);
INSERT INTO `item_weapon` VALUES (19859,'redemption',7,0,0,0,0,2,1,502,163,0);
INSERT INTO `item_weapon` VALUES (19860,'rhongomiant',8,0,0,0,0,1,1,492,159,0);
INSERT INTO `item_weapon` VALUES (19861,'kannagi',9,0,0,0,0,2,1,210,64,0);
INSERT INTO `item_weapon` VALUES (19862,'masamune',10,0,0,0,0,2,1,437,132,0);
INSERT INTO `item_weapon` VALUES (19863,'gambanteinn',11,0,0,0,0,3,1,300,90,0);
INSERT INTO `item_weapon` VALUES (19864,'hvergelmir',12,0,0,0,0,3,1,390,113,0);
INSERT INTO `item_weapon` VALUES (19865,'gandiva',25,4,0,0,0,1,1,490,117,0);
INSERT INTO `item_weapon` VALUES (19866,'armageddon',26,1,0,0,0,1,1,582,76,0);
INSERT INTO `item_weapon` VALUES (19867,'dumuzis',1,0,0,0,0,4,1,535,36,0);
INSERT INTO `item_weapon` VALUES (19868,'ursa_majors',1,0,0,0,0,4,1,566,2,0);
INSERT INTO `item_weapon` VALUES (19869,'oxyuranis',1,0,0,0,0,4,1,541,34,0);
INSERT INTO `item_weapon` VALUES (19870,'sphyras',1,0,0,0,0,4,1,540,26,0);
INSERT INTO `item_weapon` VALUES (19871,'khandroma',2,0,0,0,0,1,1,201,51,0);
INSERT INTO `item_weapon` VALUES (19872,'praxidikai',2,0,0,0,0,1,1,211,24,0);
INSERT INTO `item_weapon` VALUES (19873,'thokcha',2,0,0,0,0,1,1,190,47,0);
INSERT INTO `item_weapon` VALUES (19874,'centovente',2,0,0,0,0,1,1,186,42,0);
INSERT INTO `item_weapon` VALUES (19875,'brunello',3,0,0,0,0,2,1,236,65,0);
INSERT INTO `item_weapon` VALUES (19876,'khadga',3,0,0,0,0,2,1,252,31,0);
INSERT INTO `item_weapon` VALUES (19877,'shikargar',3,0,0,0,0,2,1,230,61,0);
INSERT INTO `item_weapon` VALUES (19878,'thibron',3,0,0,0,0,2,1,238,55,0);
INSERT INTO `item_weapon` VALUES (19879,'xiphias',4,0,0,0,0,2,1,466,133,0);
INSERT INTO `item_weapon` VALUES (19880,'fulgurante',4,0,0,0,0,2,1,480,56,0);
INSERT INTO `item_weapon` VALUES (19881,'tenebreuse',4,0,0,0,0,2,1,444,123,0);
INSERT INTO `item_weapon` VALUES (19882,'kauriraris',4,0,0,0,0,2,1,456,110,0);
INSERT INTO `item_weapon` VALUES (19883,'sacripante',5,0,0,0,0,2,1,288,80,0);
INSERT INTO `item_weapon` VALUES (19884,'ganelon',5,0,0,0,0,2,1,312,37,0);
INSERT INTO `item_weapon` VALUES (19885,'astolfo',5,0,0,0,0,2,1,276,74,0);
INSERT INTO `item_weapon` VALUES (19886,'fernagu',5,0,0,0,0,2,1,268,63,0);
INSERT INTO `item_weapon` VALUES (19887,'shamash',6,0,0,0,0,2,1,504,144,0);
INSERT INTO `item_weapon` VALUES (19888,'liushi_shan',6,0,0,0,0,2,1,514,60,0);
INSERT INTO `item_weapon` VALUES (19889,'telamon',6,0,0,0,0,2,1,482,133,0);
INSERT INTO `item_weapon` VALUES (19890,'tavatimsa',6,0,0,0,0,2,1,488,118,0);
INSERT INTO `item_weapon` VALUES (19891,'umiliati',7,0,0,0,0,2,1,528,151,0);
INSERT INTO `item_weapon` VALUES (19892,'ogresse',7,0,0,0,0,2,1,528,62,0);
INSERT INTO `item_weapon` VALUES (19893,'cloacina',7,0,0,0,0,2,1,513,142,0);
INSERT INTO `item_weapon` VALUES (19894,'basanizo',7,0,0,0,0,2,1,528,127,0);
INSERT INTO `item_weapon` VALUES (19895,'daboya',8,0,0,0,0,1,1,492,140,0);
INSERT INTO `item_weapon` VALUES (19896,'chauve-souris',8,0,0,0,0,1,1,507,59,0);
INSERT INTO `item_weapon` VALUES (19897,'nahvalr',8,0,0,0,0,1,1,480,132,0);
INSERT INTO `item_weapon` VALUES (19898,'sixgill',8,0,0,0,0,1,1,492,119,0);
INSERT INTO `item_weapon` VALUES (19899,'kasasagi',9,0,0,0,0,2,1,227,58,0);
INSERT INTO `item_weapon` VALUES (19900,'majimun',9,0,0,0,0,2,1,232,27,0);
INSERT INTO `item_weapon` VALUES (19901,'arisui',9,0,0,0,0,2,1,201,50,0);
INSERT INTO `item_weapon` VALUES (19902,'hitaki',9,0,0,0,0,2,1,216,49,0);
INSERT INTO `item_weapon` VALUES (19903,'torigashira',10,0,0,0,0,2,1,450,124,0);
INSERT INTO `item_weapon` VALUES (19904,'kawatsutsumi',10,0,0,0,0,2,1,464,51,0);
INSERT INTO `item_weapon` VALUES (19905,'kabutsuchi',10,0,0,0,0,2,1,437,116,0);
INSERT INTO `item_weapon` VALUES (19906,'kantonotachi',10,0,0,0,0,2,1,464,105,0);
INSERT INTO `item_weapon` VALUES (19907,'rose_couverte',11,0,0,0,0,3,1,310,80,0);
INSERT INTO `item_weapon` VALUES (19908,'tahtib',11,0,0,0,0,3,1,340,37,0);
INSERT INTO `item_weapon` VALUES (19909,'tutunui',11,0,0,0,0,3,1,210,52,0);
INSERT INTO `item_weapon` VALUES (19910,'ukaldi',11,0,0,0,0,3,1,288,65,0);
INSERT INTO `item_weapon` VALUES (19911,'paikea',12,0,0,0,0,3,1,402,104,0);
INSERT INTO `item_weapon` VALUES (19912,'urduja',12,0,0,0,0,3,1,412,46,0);
INSERT INTO `item_weapon` VALUES (19913,'tuahjebat',12,0,0,0,0,3,1,356,89,0);
INSERT INTO `item_weapon` VALUES (19914,'atar_i',12,0,0,0,0,3,1,366,57,0);
INSERT INTO `item_weapon` VALUES (19915,'atar_ii',12,0,0,0,0,3,1,366,57,0);
INSERT INTO `item_weapon` VALUES (19916,'atar_iii',12,0,0,0,0,3,1,366,57,0);
INSERT INTO `item_weapon` VALUES (19917,'vourukasha_i',12,0,0,0,0,3,1,366,57,0);
INSERT INTO `item_weapon` VALUES (19918,'vourukasha_ii',12,0,0,0,0,3,1,366,57,0);
INSERT INTO `item_weapon` VALUES (19919,'vourukasha_iii',12,0,0,0,0,3,1,366,57,0);
INSERT INTO `item_weapon` VALUES (19920,'vayuvata_i',12,0,0,0,0,3,1,366,57,0);
INSERT INTO `item_weapon` VALUES (19921,'vayuvata_ii',12,0,0,0,0,3,1,366,57,0);
INSERT INTO `item_weapon` VALUES (19922,'vayuvata_iii',12,0,0,0,0,3,1,366,57,0);
INSERT INTO `item_weapon` VALUES (19923,'vishrava_i',12,0,0,0,0,3,1,366,57,0);
INSERT INTO `item_weapon` VALUES (19924,'vishrava_ii',12,0,0,0,0,3,1,366,57,0);
INSERT INTO `item_weapon` VALUES (19925,'vishrava_iii',12,0,0,0,0,3,1,366,57,0);
INSERT INTO `item_weapon` VALUES (19926,'apamajas_i',12,0,0,0,0,3,1,366,57,0);
INSERT INTO `item_weapon` VALUES (19927,'apamajas_ii',12,0,0,0,0,3,1,366,57,0);
INSERT INTO `item_weapon` VALUES (19928,'apamajas_iii',12,0,0,0,0,3,1,366,57,0);
INSERT INTO `item_weapon` VALUES (19929,'haoma_i',12,0,0,0,0,3,1,366,57,0);
INSERT INTO `item_weapon` VALUES (19930,'haoma_ii',12,0,0,0,0,3,1,366,57,0);
INSERT INTO `item_weapon` VALUES (19931,'haoma_iii',12,0,0,0,0,3,1,366,57,0);
INSERT INTO `item_weapon` VALUES (19932,'arka_i',12,0,0,0,0,3,1,366,57,0);
INSERT INTO `item_weapon` VALUES (19933,'arka_ii',12,0,0,0,0,3,1,366,57,0);
INSERT INTO `item_weapon` VALUES (19934,'arka_iii',12,0,0,0,0,3,1,366,57,0);
INSERT INTO `item_weapon` VALUES (19935,'arka_iv',12,0,0,0,0,3,1,366,57,0);
INSERT INTO `item_weapon` VALUES (19936,'xsaeta_i',12,0,0,0,0,3,1,366,57,0);
INSERT INTO `item_weapon` VALUES (19937,'xsaeta_ii',12,0,0,0,0,3,1,366,57,0);
INSERT INTO `item_weapon` VALUES (19938,'xsaeta_iii',12,0,0,0,0,3,1,366,57,0);
INSERT INTO `item_weapon` VALUES (19939,'muruga',12,0,0,0,0,3,1,402,90,0);
INSERT INTO `item_weapon` VALUES (19940,'circinae',25,4,0,0,0,1,1,524,116,0);
INSERT INTO `item_weapon` VALUES (19941,'gymnogyps',25,4,0,0,0,1,1,540,44,0);
INSERT INTO `item_weapon` VALUES (19942,'terathopus',25,4,0,0,0,1,1,524,111,0);
INSERT INTO `item_weapon` VALUES (19943,'accipiter',25,4,0,0,0,1,1,524,94,0);
INSERT INTO `item_weapon` VALUES (19944,'mollfrith',26,1,0,0,0,1,1,600,63,0);
INSERT INTO `item_weapon` VALUES (19945,'aithon',26,1,0,0,0,1,1,660,21,0);
INSERT INTO `item_weapon` VALUES (19946,'erra',26,1,0,0,0,1,1,582,57,0);
INSERT INTO `item_weapon` VALUES (19947,'ataktos',26,1,0,0,0,1,1,600,53,0);
INSERT INTO `item_weapon` VALUES (19948,'conqueror',6,0,0,0,0,2,1,504,154,0);
INSERT INTO `item_weapon` VALUES (19949,'glanzfaust',1,0,0,0,0,4,1,576,51,0);
INSERT INTO `item_weapon` VALUES (19950,'yagrush',11,0,0,0,0,3,1,267,74,0);
INSERT INTO `item_weapon` VALUES (19951,'laevateinn',12,0,0,0,0,3,1,402,104,0);
INSERT INTO `item_weapon` VALUES (19952,'murgleis',3,0,0,0,0,2,1,224,65,0);
INSERT INTO `item_weapon` VALUES (19953,'vajra',2,0,0,0,0,1,1,200,53,0);
INSERT INTO `item_weapon` VALUES (19954,'burtgang',3,0,0,0,0,2,1,264,73,0);
INSERT INTO `item_weapon` VALUES (19955,'liberator',7,0,0,0,0,2,1,528,162,0);
INSERT INTO `item_weapon` VALUES (19956,'aymur',5,0,0,0,0,2,1,312,89,0);
INSERT INTO `item_weapon` VALUES (19957,'carnwenhan',2,0,0,0,0,1,1,186,48,0);
INSERT INTO `item_weapon` VALUES (19958,'gastraphetes',26,0,0,0,0,1,1,432,80,0);
INSERT INTO `item_weapon` VALUES (19959,'kogarasumaru',10,0,0,0,0,2,1,450,128,0);
INSERT INTO `item_weapon` VALUES (19960,'nagi',9,0,0,0,0,2,1,227,62,0);
INSERT INTO `item_weapon` VALUES (19961,'ryunohige',8,0,0,0,0,1,1,492,151,0);
INSERT INTO `item_weapon` VALUES (19962,'nirvana',12,0,0,0,0,3,1,402,104,0);
INSERT INTO `item_weapon` VALUES (19963,'tizona',3,0,0,0,0,2,1,236,66,0);
INSERT INTO `item_weapon` VALUES (19964,'death_penalty',26,1,0,0,0,1,1,480,64,0);
INSERT INTO `item_weapon` VALUES (19965,'kenkonken',1,0,0,0,0,4,1,529,41,0);
INSERT INTO `item_weapon` VALUES (19966,'terpsichore',2,0,0,0,0,1,1,205,53,0);
INSERT INTO `item_weapon` VALUES (19967,'tupsimati',12,0,0,0,0,3,1,402,104,0);
INSERT INTO `item_weapon` VALUES (20480,'spharai',1,0,242,242,215,4,1,596,130,0);
INSERT INTO `item_weapon` VALUES (20481,'spharai',1,0,242,242,215,4,1,596,130,0);
INSERT INTO `item_weapon` VALUES (20482,'glanzfaust',1,0,242,242,215,4,1,606,130,0);
INSERT INTO `item_weapon` VALUES (20483,'glanzfaust',1,0,242,242,215,4,1,606,130,0);
INSERT INTO `item_weapon` VALUES (20484,'kenkonken',1,0,242,242,215,4,1,559,107,0);
INSERT INTO `item_weapon` VALUES (20485,'kenkonken',1,0,242,242,215,4,1,559,107,0);
INSERT INTO `item_weapon` VALUES (20486,'verethragna',1,0,242,242,215,4,1,561,111,0);
INSERT INTO `item_weapon` VALUES (20487,'verethragna',1,0,242,242,215,4,1,561,111,0);
INSERT INTO `item_weapon` VALUES (20505,'condemners',1,0,242,242,188,4,1,564,135,0);
INSERT INTO `item_weapon` VALUES (20506,'suwaiyas',1,0,242,242,188,4,1,606,185,0);
INSERT INTO `item_weapon` VALUES (20507,'comeuppances',1,0,242,242,188,4,1,561,162,0);
INSERT INTO `item_weapon` VALUES (20508,'comeuppances_+1',1,0,242,242,188,4,1,559,163,0);
INSERT INTO `item_weapon` VALUES (20509,'spharai',1,0,269,269,228,4,1,596,182,0);
INSERT INTO `item_weapon` VALUES (20510,'glanzfaust',1,0,269,269,228,4,1,606,170,0);
INSERT INTO `item_weapon` VALUES (20511,'kenkonken',1,0,269,269,228,4,1,559,144,0);
INSERT INTO `item_weapon` VALUES (20512,'verethragna',1,0,269,269,228,4,1,561,158,0);
INSERT INTO `item_weapon` VALUES (20514,'aphelion_knuckles',1,0,0,0,0,4,1,540,1,0);
INSERT INTO `item_weapon` VALUES (20515,'godhands',1,0,269,269,228,4,1,618,197,0);
INSERT INTO `item_weapon` VALUES (20516,'denouements',1,0,242,242,188,4,1,606,165,0);
INSERT INTO `item_weapon` VALUES (20517,'fleshcarvers',1,0,242,242,188,4,1,570,114,0);
INSERT INTO `item_weapon` VALUES (20518,'eshus',1,0,228,232,188,4,1,606,154,0);
INSERT INTO `item_weapon` VALUES (20519,'hammerfists',1,0,242,242,188,4,1,561,115,0);
INSERT INTO `item_weapon` VALUES (20520,'midnights',1,0,242,242,188,4,1,564,119,0);
INSERT INTO `item_weapon` VALUES (20521,'emeici',1,0,242,242,188,4,1,606,146,0);
INSERT INTO `item_weapon` VALUES (20522,'emeici_+1',1,0,242,242,188,4,1,601,147,0);
INSERT INTO `item_weapon` VALUES (20523,'chastisers',1,0,242,242,188,4,1,570,148,0);
INSERT INTO `item_weapon` VALUES (20524,'nibiru_sainti',1,0,242,242,188,4,1,561,124,0);
INSERT INTO `item_weapon` VALUES (20525,'blurred_claws',1,0,242,242,188,4,1,576,147,0);
INSERT INTO `item_weapon` VALUES (20526,'blurred_claws_+1',1,0,242,242,188,4,2,571,148,0);
INSERT INTO `item_weapon` VALUES (20527,'fists_of_fury',1,0,242,242,188,4,1,606,142,0);
INSERT INTO `item_weapon` VALUES (20528,'fists_of_fury_+1',1,0,242,242,188,4,1,601,143,0);
INSERT INTO `item_weapon` VALUES (20529,'calved_claws',1,0,242,242,188,4,1,570,114,0);
INSERT INTO `item_weapon` VALUES (20530,'ohrmazd',1,0,242,242,188,4,1,640,141,0);
INSERT INTO `item_weapon` VALUES (20531,'homestead_cesti',1,0,203,203,167,4,1,570,118,0);
INSERT INTO `item_weapon` VALUES (20532,'worm_feelers',1,0,0,0,0,4,1,576,1,0);
INSERT INTO `item_weapon` VALUES (20533,'worm_feelers_+1',1,0,0,0,0,4,1,571,2,0);
INSERT INTO `item_weapon` VALUES (20534,'nyepel',1,0,242,242,188,4,1,561,112,0);
INSERT INTO `item_weapon` VALUES (20535,'ohtas',1,0,242,242,188,4,1,564,107,0);
INSERT INTO `item_weapon` VALUES (20536,'tinhaspa',1,0,242,242,188,4,1,606,136,0);
INSERT INTO `item_weapon` VALUES (20537,'bhakazi_sainti',1,0,215,215,167,4,1,531,96,0);
INSERT INTO `item_weapon` VALUES (20538,'bhakazi_sainti_+1',1,0,228,228,177,4,1,529,97,0);
INSERT INTO `item_weapon` VALUES (20539,'ninzas_+2',1,0,242,242,188,4,1,561,104,0);
INSERT INTO `item_weapon` VALUES (20540,'em._baghnakhs',1,0,203,203,167,4,1,531,87,0);
INSERT INTO `item_weapon` VALUES (20541,'pinion_cesti',1,0,102,102,84,4,1,480,52,0);
INSERT INTO `item_weapon` VALUES (20542,'gnafrons_adargas',1,0,108,108,84,4,1,534,50,0);
INSERT INTO `item_weapon` VALUES (20543,'maochinoli',1,0,177,177,146,4,1,576,110,0);
INSERT INTO `item_weapon` VALUES (20544,'dumuzis_-1',1,0,0,0,0,4,1,535,23,0);
INSERT INTO `item_weapon` VALUES (20545,'cama._knuckles',1,0,102,102,84,4,1,564,74,0);
INSERT INTO `item_weapon` VALUES (20546,'ninzas_+1',1,0,162,162,126,4,1,531,76,0);
INSERT INTO `item_weapon` VALUES (20547,'forefront_cesti',1,0,63,63,52,4,1,540,52,0);
INSERT INTO `item_weapon` VALUES (20548,'oatixur',1,0,228,232,188,4,1,606,141,0);
INSERT INTO `item_weapon` VALUES (20549,'rigor_baghnakhs',1,0,162,162,126,4,1,540,90,0);
INSERT INTO `item_weapon` VALUES (20550,'vineslash_cesti',1,0,0,0,0,4,1,528,32,0);
INSERT INTO `item_weapon` VALUES (20551,'akua_sainti',1,0,0,0,0,4,1,531,35,0);
INSERT INTO `item_weapon` VALUES (20552,'akua_sainti_+1',1,0,0,0,0,4,1,529,36,0);
INSERT INTO `item_weapon` VALUES (20553,'ninzas',1,0,54,54,42,4,1,531,28,0);
INSERT INTO `item_weapon` VALUES (20554,'tlalpoloani',1,0,63,63,52,4,1,576,74,0);
INSERT INTO `item_weapon` VALUES (20555,'mandau',2,0,242,242,228,1,1,176,91,0);
INSERT INTO `item_weapon` VALUES (20556,'mandau',2,0,242,242,228,1,1,176,91,0);
INSERT INTO `item_weapon` VALUES (20557,'terpsichore',2,0,242,242,215,1,1,205,102,0);
INSERT INTO `item_weapon` VALUES (20558,'terpsichore',2,0,242,242,228,1,1,205,102,0);
INSERT INTO `item_weapon` VALUES (20559,'vajra',2,0,242,242,215,1,1,200,99,0);
INSERT INTO `item_weapon` VALUES (20560,'vajra',2,0,242,242,215,1,1,200,99,0);
INSERT INTO `item_weapon` VALUES (20561,'carnwenhan',2,0,242,242,228,1,1,186,92,0);
INSERT INTO `item_weapon` VALUES (20562,'carnwenhan',2,0,242,242,228,1,1,186,92,0);
INSERT INTO `item_weapon` VALUES (20563,'twashtar',2,0,242,242,228,1,1,176,89,0);
INSERT INTO `item_weapon` VALUES (20564,'twashtar',2,0,242,242,228,1,1,176,89,0);
INSERT INTO `item_weapon` VALUES (20568,'wind_knife_+1',2,0,0,0,0,1,1,189,2,0);
INSERT INTO `item_weapon` VALUES (20569,'esikuva',2,0,0,0,0,1,1,180,1,0);
INSERT INTO `item_weapon` VALUES (20570,'norgish_dagger',2,0,0,0,0,1,1,180,1,0);
INSERT INTO `item_weapon` VALUES (20571,'infiltrator',2,0,0,0,0,1,1,180,1,0);
INSERT INTO `item_weapon` VALUES (20573,'aern_dagger',2,0,0,0,0,1,1,180,1,0);       -- Aern Dagger: DMG:1 Delay:180
INSERT INTO `item_weapon` VALUES (20574,'aern_dagger_ii',2,0,0,0,0,1,1,180,1,0);    -- Aern Dagger II: DMG:1 Delay:180
INSERT INTO `item_weapon` VALUES (20576,'qutrub_knife',2,0,0,0,0,1,1,180,1,0);      -- Qutrub Knife: DMG:1 Delay:180
INSERT INTO `item_weapon` VALUES (20577,'chicken_knife_ii',2,0,0,0,0,1,1,200,1,0);  -- Chicken knife II: DMG:1 Delay:200
INSERT INTO `item_weapon` VALUES (20578,'wind_knife',2,0,0,0,0,1,1,195,1,0);
INSERT INTO `item_weapon` VALUES (20579,'skinflayer',2,0,242,242,188,1,1,210,116,0);
INSERT INTO `item_weapon` VALUES (20580,'kustawi',2,0,242,242,188,1,1,195,113,0);
INSERT INTO `item_weapon` VALUES (20581,'kustawi_+1',2,0,242,242,188,1,1,189,114,0);
INSERT INTO `item_weapon` VALUES (20583,'mandau',2,0,269,269,228,1,1,176,124,0);
INSERT INTO `item_weapon` VALUES (20584,'terpsichore',2,0,269,269,228,1,1,205,128,0);
INSERT INTO `item_weapon` VALUES (20585,'vajra',2,0,269,269,228,1,1,200,125,0);
INSERT INTO `item_weapon` VALUES (20586,'carnwenhan',2,0,269,269,255,1,1,186,116,0);
INSERT INTO `item_weapon` VALUES (20587,'twashtar',2,0,269,269,228,1,1,176,124,0);
INSERT INTO `item_weapon` VALUES (20592,'sangoma',2,0,242,242,188,1,1,200,129,0);
INSERT INTO `item_weapon` VALUES (20593,'hedron_dagger',2,0,0,0,0,1,1,150,1,0);  -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (20594,'aeneas',2,0,269,269,228,1,1,200,140,0);
INSERT INTO `item_weapon` VALUES (20595,'malevolence',2,0,242,242,201,1,1,201,94,0);
INSERT INTO `item_weapon` VALUES (20596,'taming_sari',2,0,242,242,201,1,1,211,110,0);
INSERT INTO `item_weapon` VALUES (20597,'enchufla',2,0,242,242,203,1,1,201,107,0);
INSERT INTO `item_weapon` VALUES (20598,'shijo',2,0,242,242,188,1,1,195,103,0);
INSERT INTO `item_weapon` VALUES (20599,'kali',2,0,242,242,201,1,1,201,100,0);
INSERT INTO `item_weapon` VALUES (20600,'nibiru_knife',2,0,242,242,188,1,1,183,104,0);
INSERT INTO `item_weapon` VALUES (20601,'blurred_knife',2,0,242,242,118,1,1,196,109,0);
INSERT INTO `item_weapon` VALUES (20602,'blurred_knife_+1',2,0,242,242,118,1,2,189,93,0);
INSERT INTO `item_weapon` VALUES (20603,'ternion_dagger',2,0,228,228,188,1,1,183,99,0);
INSERT INTO `item_weapon` VALUES (20604,'ternion_dagger_+1',2,0,228,228,188,1,1,175,100,0);
INSERT INTO `item_weapon` VALUES (20605,'odium',2,0,242,242,188,1,1,208,113,0);
INSERT INTO `item_weapon` VALUES (20606,'anathema_harpe',2,0,228,228,118,1,1,210,113,0);
INSERT INTO `item_weapon` VALUES (20607,'anathema_harpe_+1',2,0,228,228,118,1,1,201,114,0);
INSERT INTO `item_weapon` VALUES (20608,'jugo_kukri',2,0,242,242,188,1,1,150,81,0);
INSERT INTO `item_weapon` VALUES (20609,'jugo_kukri_+1',2,0,242,242,188,1,1,142,82,0);
INSERT INTO `item_weapon` VALUES (20610,'rhadamanthus',2,0,242,242,118,1,1,195,106,0);
INSERT INTO `item_weapon` VALUES (20611,'sangarius',3,0,228,228,188,2,1,290,157,0);
INSERT INTO `item_weapon` VALUES (20612,'sangarius_+1',3,0,228,228,188,2,1,281,158,0);
INSERT INTO `item_weapon` VALUES (20613,'pukulatmuj',3,0,242,242,188,2,1,231,115,0);
INSERT INTO `item_weapon` VALUES (20614,'pukulatmuj_+1',3,0,242,242,188,2,1,225,116,0);
INSERT INTO `item_weapon` VALUES (20615,'levante_dagger',2,0,228,228,188,1,1,183,95,0);
INSERT INTO `item_weapon` VALUES (20616,'ipetam',2,0,242,242,188,1,1,220,115,0);
INSERT INTO `item_weapon` VALUES (20617,'homestead_dagger',2,0,228,228,188,1,1,183,99,0); -- DMG:99 Delay:183 Accuracy+27 Evasion+27 Dagger skill +228 Parrying skill +228 Magic Accuracy skill +188 Reives: "Save TP"+400 Occasionally attacks twice
INSERT INTO `item_weapon` VALUES (20618,'sandung',2,0,242,242,188,1,1,200,102,0);
INSERT INTO `item_weapon` VALUES (20619,'polyhymnia',2,0,242,242,188,1,1,194,95,0);
INSERT INTO `item_weapon` VALUES (20620,'sabebus',2,0,242,242,188,1,1,196,101,0);
INSERT INTO `item_weapon` VALUES (20621,'nanti_knife',2,0,215,215,167,1,1,195,100,0);
INSERT INTO `item_weapon` VALUES (20622,'nanti_knife_+1',2,0,228,228,177,1,1,190,101,0);
INSERT INTO `item_weapon` VALUES (20623,'leisilonu_+2',2,0,242,242,188,1,1,183,90,0);
INSERT INTO `item_weapon` VALUES (20624,'eminent_dagger',2,0,203,203,167,1,1,183,85,0);
INSERT INTO `item_weapon` VALUES (20625,'secespita',2,0,108,108,84,1,1,205,82,0);
INSERT INTO `item_weapon` VALUES (20626,'blitto_needle',2,0,102,102,84,1,1,150,60,0);
INSERT INTO `item_weapon` VALUES (20627,'surcoufs_jambiya',2,0,108,108,84,1,1,201,77,0);
INSERT INTO `item_weapon` VALUES (20628,'mindmeld_kris',2,0,102,102,84,1,1,192,77,0);
INSERT INTO `item_weapon` VALUES (20629,'legato_dagger',2,0,102,102,84,1,1,201,70,0);
INSERT INTO `item_weapon` VALUES (20630,'atoyac',2,0,188,188,146,1,1,200,97,0);
INSERT INTO `item_weapon` VALUES (20631,'khandroma_-1',2,0,0,0,0,1,1,201,48,0);
INSERT INTO `item_weapon` VALUES (20632,'vanir_knife',2,0,242,242,188,1,1,205,111,0);
INSERT INTO `item_weapon` VALUES (20633,'cama._dagger',2,0,108,108,84,1,1,211,75,0);
INSERT INTO `item_weapon` VALUES (20634,'leisilonu_+1',2,0,162,162,128,1,1,183,75,0);
INSERT INTO `item_weapon` VALUES (20635,'forefront_dagger',2,0,63,63,52,1,1,183,53,0);
INSERT INTO `item_weapon` VALUES (20636,'izhiikoh',2,0,242,242,188,1,1,200,108,0);
INSERT INTO `item_weapon` VALUES (20637,'aphotic_kukri',2,0,162,162,126,1,1,200,91,0);
INSERT INTO `item_weapon` VALUES (20638,'coalition_dirk',2,0,0,0,0,1,1,211,47,0);
INSERT INTO `item_weapon` VALUES (20639,'oxidant_baselard',2,0,0,0,0,1,1,186,43,0);
INSERT INTO `item_weapon` VALUES (20640,'nitric_baselard',2,0,0,0,0,1,1,181,44,0);
INSERT INTO `item_weapon` VALUES (20641,'leisilonu',2,0,54,54,42,1,1,183,52,0);
INSERT INTO `item_weapon` VALUES (20642,'tzustes_knife_+1',2,0,0,0,0,1,1,189,51,0);
INSERT INTO `item_weapon` VALUES (20643,'macoquetza',2,0,67,67,52,1,1,200,64,0);
INSERT INTO `item_weapon` VALUES (20644,'tzustes_knife',2,0,0,0,0,1,1,195,50,0);
INSERT INTO `item_weapon` VALUES (20645,'excalibur',3,0,242,242,228,2,1,233,121,0);
INSERT INTO `item_weapon` VALUES (20646,'excalibur',3,0,242,242,228,2,1,233,121,0);
INSERT INTO `item_weapon` VALUES (20647,'murgleis',3,0,242,242,228,2,1,224,111,0);
INSERT INTO `item_weapon` VALUES (20648,'murgleis',3,0,242,242,228,2,1,224,111,0);
INSERT INTO `item_weapon` VALUES (20649,'burtgang',3,0,242,242,215,2,1,264,131,0);
INSERT INTO `item_weapon` VALUES (20650,'burtgang',3,0,242,242,215,2,1,264,131,0);
INSERT INTO `item_weapon` VALUES (20651,'tizona',3,0,242,242,228,2,1,236,117,0);
INSERT INTO `item_weapon` VALUES (20652,'tizona',3,0,242,242,228,2,1,236,117,0);
INSERT INTO `item_weapon` VALUES (20653,'almace',3,0,242,242,215,2,1,224,114,0);
INSERT INTO `item_weapon` VALUES (20654,'almace',3,0,242,242,215,2,1,224,114,0);
INSERT INTO `item_weapon` VALUES (20655,'archdukes_sword',3,0,0,0,0,2,1,240,144,0);       -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (20656,'ja_ja_sword',3,0,0,0,0,2,1,233,1,0);             -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (20663,'ice_brand',3,0,0,0,0,2,1,264,201,0);             -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (20664,'flametongue',3,0,0,0,0,2,1,264,201,0);           -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (20665,'kam_lanaut_s_sword',3,0,0,0,0,2,1,240,1,0);      -- Kam'lanaut's sword: DMG:1 Delay:240
INSERT INTO `item_weapon` VALUES (20666,'blizzard_brand',3,0,0,0,0,2,1,240,1,0);          -- Blizzard Brand: DMG:1 Delay:240
INSERT INTO `item_weapon` VALUES (20667,'blizzard_brand_+1',3,0,0,0,0,2,1,233,2,0);       -- DMG:2 Delay:233 Additional effect: Ice damage Enchantment: "Blizzard"
INSERT INTO `item_weapon` VALUES (20668,'firetongue',3,0,0,0,0,2,1,240,1,0);              -- DMG:1 Delay:240
INSERT INTO `item_weapon` VALUES (20669,'firetongue_+1',3,0,0,0,0,2,1,233,2,0);           -- DMG:2 Delay:233 Additional effect: Fire damage Enchantment: "Fire"
INSERT INTO `item_weapon` VALUES (20670,'macana',3,0,0,0,0,2,1,233,1,0);                  -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (20672,'ice_brand',3,0,269,269,269,2,1,264,187,0);
INSERT INTO `item_weapon` VALUES (20673,'flametongue',3,0,269,269,269,2,1,264,187,0); -- DMG:187 Delay:264
INSERT INTO `item_weapon` VALUES (20674,'aern_sword',3,0,0,0,0,2,1,240,1,0);              -- DMG:1 Delay:240
INSERT INTO `item_weapon` VALUES (20675,'aern_sword_ii',3,0,0,0,0,2,1,240,1,0);           -- DMG:1 Delay:240
INSERT INTO `item_weapon` VALUES (20677,'colada',3,0,242,242,201,2,1,240,140,0);
INSERT INTO `item_weapon` VALUES (20678,'firangi',3,0,242,242,188,2,1,264,170,0);
INSERT INTO `item_weapon` VALUES (20679,'tanmogayi',3,0,242,242,188,2,1,288,176,0);
INSERT INTO `item_weapon` VALUES (20680,'tanmogayi_+1',3,0,242,242,188,2,1,280,177,0);
INSERT INTO `item_weapon` VALUES (20681,'flyssa',3,0,242,242,188,2,1,240,146,0);
INSERT INTO `item_weapon` VALUES (20682,'flyssa_+1',3,0,242,242,188,2,1,233,147,0);
INSERT INTO `item_weapon` VALUES (20683,'zantetsuken',3,0,242,242,228,2,1,236,167,0);
INSERT INTO `item_weapon` VALUES (20685,'excalibur',3,0,269,269,255,2,1,233,164,0);
INSERT INTO `item_weapon` VALUES (20686,'murgleis',3,0,269,269,255,2,1,224,140,0);
INSERT INTO `item_weapon` VALUES (20687,'burtgang',3,0,269,269,255,2,1,264,165,0);
INSERT INTO `item_weapon` VALUES (20688,'tizona',3,0,269,269,255,2,1,236,147,0);
INSERT INTO `item_weapon` VALUES (20689,'almace',3,0,269,269,255,2,1,224,158,0);
INSERT INTO `item_weapon` VALUES (20690,'reikiko',3,0,242,242,188,2,1,268,164,0);
INSERT INTO `item_weapon` VALUES (20691,'kyukoto',3,0,0,0,0,2,1,236,1,0);  -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (20694,'fermion_sword',3,0,0,0,0,2,1,240,1,0);
INSERT INTO `item_weapon` VALUES (20695,'sequence',3,0,269,269,242,2,1,240,168,0);
INSERT INTO `item_weapon` VALUES (20696,'combuster',3,0,228,228,188,2,1,277,161,0);
INSERT INTO `item_weapon` VALUES (20697,'combuster_+1',3,0,228,228,188,2,1,270,162,0);
INSERT INTO `item_weapon` VALUES (20698,'fettering_blade',3,0,242,242,201,2,1,231,134,0);
INSERT INTO `item_weapon` VALUES (20699,'koboto',3,0,242,242,188,2,1,240,144,0);
INSERT INTO `item_weapon` VALUES (20700,'nixxer',3,0,242,242,188,2,1,240,130,0);
INSERT INTO `item_weapon` VALUES (20701,'iris',3,0,242,242,201,2,1,240,128,0);
INSERT INTO `item_weapon` VALUES (20702,'emissary',3,0,242,242,201,2,1,240,123,0);
INSERT INTO `item_weapon` VALUES (20703,'deacon_saber',3,0,242,242,201,2,1,240,145,0);
INSERT INTO `item_weapon` VALUES (20704,'deacon_sword',3,0,242,242,188,2,1,264,158,0);
INSERT INTO `item_weapon` VALUES (20705,'brilliance',3,0,242,242,201,2,1,228,120,0);
INSERT INTO `item_weapon` VALUES (20706,'vampirism',3,0,242,242,201,1,1,240,127,0);
INSERT INTO `item_weapon` VALUES (20707,'medeina_kilij',3,0,242,242,201,2,1,236,130,0);
INSERT INTO `item_weapon` VALUES (20708,'demersal_degen',3,0,242,242,188,1,2,224,109,0);
INSERT INTO `item_weapon` VALUES (20709,'demers._degen_+1',3,0,242,242,188,1,2,218,110,0);
INSERT INTO `item_weapon` VALUES (20710,'nibiru_blade',3,0,242,242,188,2,1,236,133,0);
INSERT INTO `item_weapon` VALUES (20711,'blurred_sword',3,0,242,242,188,2,1,268,135,0);
INSERT INTO `item_weapon` VALUES (20712,'blurred_sword_+1',3,0,242,242,188,2,2,250,115,0);
INSERT INTO `item_weapon` VALUES (20713,'excalipoor',3,0,0,0,0,2,1,240,1,0);
INSERT INTO `item_weapon` VALUES (20714,'excalipoor_ii',3,0,0,0,0,2,1,233,2,0);
INSERT INTO `item_weapon` VALUES (20715,'acclimator',3,0,242,242,188,2,1,240,130,0);
INSERT INTO `item_weapon` VALUES (20716,'perfervid_sword',3,0,242,242,188,2,1,236,110,0);
INSERT INTO `item_weapon` VALUES (20717,'arendsi_fleuret',3,0,228,228,188,1,1,224,119,0);
INSERT INTO `item_weapon` VALUES (20718,'claidheamh_soluis',3,0,242,242,188,2,1,270,142,0);
INSERT INTO `item_weapon` VALUES (20719,'homestead_blade',3,0,228,228,188,2,1,247,133,0); -- DMG:133 Delay:247 Attack+26 Sword skill +228 Parrying skill +228 Magic Accuracy skill +188 Reives: "Save TP"+400 Occasionally attacks twice
INSERT INTO `item_weapon` VALUES (20720,'egeking',3,0,242,242,188,2,1,236,124,0);
INSERT INTO `item_weapon` VALUES (20721,'mimesis',3,0,242,242,188,2,1,236,128,0);
INSERT INTO `item_weapon` VALUES (20722,'usonmunku',3,0,242,242,188,2,1,231,132,0);
INSERT INTO `item_weapon` VALUES (20723,'dija_sword',3,0,203,203,167,2,1,272,139,0);
INSERT INTO `item_weapon` VALUES (20724,'dija_sword_+1',3,0,215,215,177,2,1,264,140,0);
INSERT INTO `item_weapon` VALUES (20725,'iztaasu_+2',3,0,242,242,188,2,1,236,115,0);
INSERT INTO `item_weapon` VALUES (20726,'eminent_scimitar',3,0,215,215,167,2,1,264,122,0);
INSERT INTO `item_weapon` VALUES (20727,'tabahi_fleuret',3,0,102,102,84,1,1,221,89,0);
INSERT INTO `item_weapon` VALUES (20728,'kheshig_blade',3,0,108,108,84,2,1,240,96,0);
INSERT INTO `item_weapon` VALUES (20729,'vivifiante',3,0,108,108,84,2,1,225,90,0);
INSERT INTO `item_weapon` VALUES (20730,'predatrice',3,0,108,108,84,2,1,236,95,0);
INSERT INTO `item_weapon` VALUES (20731,'xiutleato',3,0,188,188,146,2,1,240,116,0);
INSERT INTO `item_weapon` VALUES (20732,'brunello_-1',3,0,0,0,0,2,1,236,61,0);
INSERT INTO `item_weapon` VALUES (20733,'anahera_saber',3,0,242,242,188,2,1,240,130,0);
INSERT INTO `item_weapon` VALUES (20734,'anahera_sword',3,0,228,228,188,2,1,264,143,0);
INSERT INTO `item_weapon` VALUES (20735,'cama._blade',3,0,108,108,84,2,1,240,86,0);
INSERT INTO `item_weapon` VALUES (20736,'iztaasu_+1',3,0,162,162,126,2,1,236,97,0);
INSERT INTO `item_weapon` VALUES (20737,'forefront_blade',3,0,63,63,52,2,1,247,71,0);
INSERT INTO `item_weapon` VALUES (20738,'buramenkah',3,0,242,242,188,2,1,240,130,0);
INSERT INTO `item_weapon` VALUES (20739,'halachuinic_sword',3,0,162,162,126,2,1,228,104,0);
INSERT INTO `item_weapon` VALUES (20740,'camatlatia',3,0,67,67,52,2,1,240,76,0);
INSERT INTO `item_weapon` VALUES (20741,'coalition_blade',3,0,0,0,0,2,1,240,60,0);
INSERT INTO `item_weapon` VALUES (20742,'iztaasu',3,0,54,54,42,2,1,236,68,0);
INSERT INTO `item_weapon` VALUES (20743,'bihkah_sword_+1',3,0,0,0,0,2,1,225,63,0);
INSERT INTO `item_weapon` VALUES (20744,'bihkah_sword',3,0,0,0,0,2,1,231,62,0);
INSERT INTO `item_weapon` VALUES (20745,'ragnarok',4,0,242,242,228,2,1,431,224,0);
INSERT INTO `item_weapon` VALUES (20746,'ragnarok',4,0,242,242,228,2,1,431,224,0);
INSERT INTO `item_weapon` VALUES (20747,'caladbolg',4,0,242,242,228,2,1,430,218,0);
INSERT INTO `item_weapon` VALUES (20748,'caladbolg',4,0,242,242,228,2,1,430,218,0);
INSERT INTO `item_weapon` VALUES (20749,'trial_blade',4,0,108,108,96,2,1,489,172,300);
INSERT INTO `item_weapon` VALUES (20750,'lexeme_blade',4,0,242,242,215,2,1,489,226,0);
INSERT INTO `item_weapon` VALUES (20751,'lexeme_blade',4,0,242,242,215,2,1,489,228,0);
INSERT INTO `item_weapon` VALUES (20752,'lexeme_blade',4,0,242,242,215,2,1,489,231,0);
INSERT INTO `item_weapon` VALUES (20753,'epeolatry',4,0,242,242,215,2,1,489,243,0);
INSERT INTO `item_weapon` VALUES (20754,'malfeasance',4,0,242,242,188,2,1,480,297,0);
INSERT INTO `item_weapon` VALUES (20755,'malfeasance_+1',4,0,242,242,188,2,1,466,298,0);
INSERT INTO `item_weapon` VALUES (20756,'soulcleaver',4,0,228,228,188,2,1,489,280,0);
INSERT INTO `item_weapon` VALUES (20757,'foreshock_sword',4,0,242,242,188,2,1,504,273,0);
INSERT INTO `item_weapon` VALUES (20758,'mekosuchus_blade',4,0,228,228,188,2,1,504,273,0);
INSERT INTO `item_weapon` VALUES (20759,'macbain',4,0,242,242,188,2,1,510,268,0);
INSERT INTO `item_weapon` VALUES (20760,'home._claymore',4,0,242,242,188,2,1,444,240,0);  -- DMG:240 Delay:444 Great Sword skill +242 Parrying skill +242 Magic Accuracy skill +188 Reives: "Save TP"+400 Occasionally attacks twice
INSERT INTO `item_weapon` VALUES (20761,'aettir',4,0,242,242,188,2,1,480,263,0);
INSERT INTO `item_weapon` VALUES (20762,'ukudyoni',4,0,242,242,188,2,1,480,261,0);
INSERT INTO `item_weapon` VALUES (20763,'kbiroj',4,0,242,242,188,2,1,456,242,0);
INSERT INTO `item_weapon` VALUES (20764,'crobaci_+2',4,0,228,228,188,2,1,501,245,0);
INSERT INTO `item_weapon` VALUES (20765,'tunglmyrkvi',4,0,228,228,188,2,1,489,264,0);
INSERT INTO `item_weapon` VALUES (20766,'eminent_sword',4,0,215,215,167,2,1,430,199,0);
INSERT INTO `item_weapon` VALUES (20767,'medicor_sword',4,0,108,108,84,2,1,456,183,0);
INSERT INTO `item_weapon` VALUES (20768,'kaquljaan',4,0,188,188,148,2,1,480,233,0);
INSERT INTO `item_weapon` VALUES (20769,'xiphias_-1',4,0,0,0,0,2,1,466,126,0);
INSERT INTO `item_weapon` VALUES (20770,'mesyohi_sword',4,0,242,242,188,2,1,456,247,0);
INSERT INTO `item_weapon` VALUES (20771,'cama._claymore',4,0,108,108,0,2,1,456,173,0);
INSERT INTO `item_weapon` VALUES (20772,'voay_sword_-1',4,0,51,51,42,2,1,504,135,0);
INSERT INTO `item_weapon` VALUES (20773,'voay_sword',4,0,76,76,63,2,1,504,189,0);
INSERT INTO `item_weapon` VALUES (20774,'voay_sword_+1',4,0,89,89,73,2,1,489,190,0);
INSERT INTO `item_weapon` VALUES (20775,'crobaci_+1',4,0,153,153,126,2,1,501,206,0);
INSERT INTO `item_weapon` VALUES (20776,'beorc_sword',4,0,108,113,84,2,1,480,193,0);
INSERT INTO `item_weapon` VALUES (20777,'f.front_claymore',4,0,67,67,52,2,1,444,128,0);
INSERT INTO `item_weapon` VALUES (20778,'bereaver',4,0,162,162,126,2,1,456,209,0);
INSERT INTO `item_weapon` VALUES (20779,'senbaak_nagan',4,0,215,215,167,2,1,480,246,0);
INSERT INTO `item_weapon` VALUES (20780,'senbaak_nagan_+1',4,0,228,228,177,2,1,466,247,0);
INSERT INTO `item_weapon` VALUES (20781,'sowilo_claymore',4,0,0,0,0,2,1,444,15,0);
INSERT INTO `item_weapon` VALUES (20782,'coalition_sword',4,0,0,0,0,2,1,480,119,0);
INSERT INTO `item_weapon` VALUES (20783,'uruz_blade',4,0,0,0,0,2,1,456,83,0);
INSERT INTO `item_weapon` VALUES (20784,'uruz_blade_+1',4,0,0,0,0,2,1,443,84,0);
INSERT INTO `item_weapon` VALUES (20785,'thurisaz_blade',4,0,0,0,0,2,1,480,120,0);
INSERT INTO `item_weapon` VALUES (20786,'thurisaz_blade_+1',4,0,0,0,0,2,1,466,121,0);
INSERT INTO `item_weapon` VALUES (20787,'crobaci',4,0,54,54,42,2,1,501,141,0);
INSERT INTO `item_weapon` VALUES (20788,'hatzoaar_sword_+1',4,0,0,0,0,2,1,431,129,0);
INSERT INTO `item_weapon` VALUES (20789,'hatzoaar_sword',4,0,0,0,0,2,1,444,128,0);
INSERT INTO `item_weapon` VALUES (20790,'guttler',5,0,242,242,215,2,1,280,145,0);
INSERT INTO `item_weapon` VALUES (20791,'guttler',5,0,242,242,215,2,1,280,145,0);
INSERT INTO `item_weapon` VALUES (20792,'aymur',5,0,242,242,215,2,1,312,155,0);
INSERT INTO `item_weapon` VALUES (20793,'aymur',5,0,242,242,215,2,1,312,155,0);
INSERT INTO `item_weapon` VALUES (20794,'farsha',5,0,242,242,215,2,1,276,140,0);
INSERT INTO `item_weapon` VALUES (20795,'farsha',5,0,242,242,215,2,1,276,140,0);
INSERT INTO `item_weapon` VALUES (20796,'purgation',5,0,242,242,188,2,1,288,156,0);
INSERT INTO `item_weapon` VALUES (20797,'skullrender',5,0,242,242,188,2,1,296,164,0);
INSERT INTO `item_weapon` VALUES (20798,'deacon_tabar',5,0,242,242,188,2,1,288,173,0);
INSERT INTO `item_weapon` VALUES (20799,'mdomo_axe',5,0,242,242,188,2,1,276,154,0);
INSERT INTO `item_weapon` VALUES (20800,'mdomo_axe_+1',5,0,242,242,188,2,1,268,155,0);
INSERT INTO `item_weapon` VALUES (20801,'nibiru_tabar',5,0,242,242,188,2,1,276,156,0);
INSERT INTO `item_weapon` VALUES (20802,'blurred_axe',5,0,242,242,188,2,1,340,161,0);
INSERT INTO `item_weapon` VALUES (20803,'blurred_axe_+1',5,0,242,242,188,2,2,333,136,0);
INSERT INTO `item_weapon` VALUES (20804,'perun',5,0,242,242,188,2,1,288,156,0);
INSERT INTO `item_weapon` VALUES (20805,'perun_+1',5,0,242,242,188,2,1,280,157,0);
INSERT INTO `item_weapon` VALUES (20806,'buramgh',5,0,242,242,188,2,1,288,156,0);
INSERT INTO `item_weapon` VALUES (20807,'buramgh_+1',5,0,242,242,188,2,1,280,157,0);
INSERT INTO `item_weapon` VALUES (20808,'tramontane_axe',5,0,242,242,188,2,1,288,156,0);
INSERT INTO `item_weapon` VALUES (20809,'kumbhakarna',5,0,242,242,188,2,1,322,169,0);
INSERT INTO `item_weapon` VALUES (20810,'homestead_axe',5,0,242,242,188,2,1,288,156,0);   -- DMG:156 Delay:288 Axe skill +242 Parrying skill +242 Magic Accuracy skill +188 Reives: "Save TP"+400 Occasionally attacks twice
INSERT INTO `item_weapon` VALUES (20811,'arktoi',5,0,242,242,188,2,1,276,150,0);
INSERT INTO `item_weapon` VALUES (20812,'izizoeksi',5,0,242,242,188,2,1,288,156,0);
INSERT INTO `item_weapon` VALUES (20813,'emxgha',5,0,242,242,188,2,1,312,164,0);
INSERT INTO `item_weapon` VALUES (20814,'budliqa',5,0,215,215,167,2,1,312,160,0);
INSERT INTO `item_weapon` VALUES (20815,'budliqa_+1',5,0,228,228,177,2,1,303,161,0);
INSERT INTO `item_weapon` VALUES (20816,'faizzeer_+2',5,0,242,242,188,2,1,288,141,0);
INSERT INTO `item_weapon` VALUES (20817,'eminent_axe',5,0,215,215,167,2,1,288,134,0);
INSERT INTO `item_weapon` VALUES (20818,'hurlbat',5,0,108,108,84,2,1,288,104,0);
INSERT INTO `item_weapon` VALUES (20819,'antican_axe',5,0,108,108,84,2,1,276,90,0);
INSERT INTO `item_weapon` VALUES (20820,'hatxiik',5,0,188,188,146,2,1,288,140,0);
INSERT INTO `item_weapon` VALUES (20821,'sacripante_-1',5,0,0,0,0,2,1,288,76,0);
INSERT INTO `item_weapon` VALUES (20822,'anahera_tabar',5,0,242,242,188,2,1,288,156,0);
INSERT INTO `item_weapon` VALUES (20823,'cama._axe',5,0,108,108,84,2,1,276,99,0);
INSERT INTO `item_weapon` VALUES (20824,'faizzeer_+1',5,0,162,162,126,2,1,288,119,0);
INSERT INTO `item_weapon` VALUES (20825,'forefront_axe',5,0,67,67,52,2,1,288,83,0);
INSERT INTO `item_weapon` VALUES (20826,'hunahpu',5,0,188,188,146,2,1,288,140,0);
INSERT INTO `item_weapon` VALUES (20827,'kerehcatl',5,0,242,242,188,2,1,288,156,0);
INSERT INTO `item_weapon` VALUES (20828,'brethren_axe',5,0,162,162,126,2,1,288,132,0);
INSERT INTO `item_weapon` VALUES (20829,'icoyoca',5,0,67,67,52,2,1,288,92,0);
INSERT INTO `item_weapon` VALUES (20830,'coalition_axe',5,0,0,0,0,2,1,276,73,0);
INSERT INTO `item_weapon` VALUES (20831,'aalak_axe',5,0,0,0,0,2,1,289,75,0);
INSERT INTO `item_weapon` VALUES (20832,'aalak_axe_+1',5,0,0,0,0,2,1,281,76,0);
INSERT INTO `item_weapon` VALUES (20833,'faizzeer',5,0,54,54,42,2,1,288,81,0);
INSERT INTO `item_weapon` VALUES (20835,'bravura',6,0,242,242,215,2,1,488,253,0);
INSERT INTO `item_weapon` VALUES (20836,'bravura',6,0,242,242,215,2,1,488,253,0);
INSERT INTO `item_weapon` VALUES (20837,'conqueror',6,0,242,242,215,2,1,504,251,0);
INSERT INTO `item_weapon` VALUES (20838,'conqueror',6,0,242,242,215,2,1,504,251,0);
INSERT INTO `item_weapon` VALUES (20839,'ukonvasara',6,0,242,242,215,2,1,482,245,0);
INSERT INTO `item_weapon` VALUES (20840,'ukonvasara',6,0,242,242,215,2,1,482,245,0);
INSERT INTO `item_weapon` VALUES (20842,'reikiono',6,0,242,242,188,2,1,504,303,0);
INSERT INTO `item_weapon` VALUES (20843,'chango',6,0,269,269,228,2,1,480,336,0);
INSERT INTO `item_weapon` VALUES (20844,'ferocity',6,0,242,242,188,2,1,504,285,0);
INSERT INTO `item_weapon` VALUES (20845,'instigator',6,0,242,242,188,2,1,504,275,0);
INSERT INTO `item_weapon` VALUES (20846,'jokushuono',6,0,242,242,188,2,1,504,302,0);
INSERT INTO `item_weapon` VALUES (20847,'router',6,0,242,242,188,2,1,504,295,0);
INSERT INTO `item_weapon` VALUES (20848,'nibiru_chopper',6,0,242,242,188,2,1,504,293,0);
INSERT INTO `item_weapon` VALUES (20849,'blurred_cleaver',6,0,242,242,188,2,1,504,272,0);
INSERT INTO `item_weapon` VALUES (20850,'blurred_cleaver_+1',6,0,242,242,188,2,2,489,231,0);
INSERT INTO `item_weapon` VALUES (20851,'aizkora',6,0,242,242,188,2,1,504,276,0);
INSERT INTO `item_weapon` VALUES (20852,'aizkora_+1',6,0,242,242,188,2,1,489,277,0);
INSERT INTO `item_weapon` VALUES (20853,'beheader',6,0,242,242,188,2,1,504,273,0);
INSERT INTO `item_weapon` VALUES (20854,'beheader_+1',6,0,242,242,188,2,1,489,274,0);
INSERT INTO `item_weapon` VALUES (20855,'devivifier',6,0,242,242,188,2,1,504,285,0);
INSERT INTO `item_weapon` VALUES (20856,'phreatic_axe',6,0,242,242,188,2,1,504,274,0);
INSERT INTO `item_weapon` VALUES (20857,'svarga',6,0,242,242,188,2,1,545,286,0);
INSERT INTO `item_weapon` VALUES (20858,'lightreaver',6,0,242,242,188,2,1,504,273,0);
INSERT INTO `item_weapon` VALUES (20859,'home._labrys',6,0,242,242,188,2,1,504,273,0);    -- DMG:273 Delay:504 Great Axe skill +242 Parrying skill +242 Magic Accuracy skill +188 Reives: "Save TP"+400 Occasionally attacks twice
INSERT INTO `item_weapon` VALUES (20860,'minos',6,0,242,242,188,2,1,504,274,0);
INSERT INTO `item_weapon` VALUES (20861,'qalgwer',6,0,242,242,188,2,1,504,272,0);
INSERT INTO `item_weapon` VALUES (20862,'lekboza',6,0,242,242,188,2,1,504,268,0);
INSERT INTO `item_weapon` VALUES (20863,'iclamar_+2',6,0,242,242,188,2,1,504,247,0);
INSERT INTO `item_weapon` VALUES (20864,'castigation',6,0,242,242,188,2,1,504,273,0);
INSERT INTO `item_weapon` VALUES (20865,'eminent_voulge',6,0,215,215,167,2,1,504,234,0);
INSERT INTO `item_weapon` VALUES (20866,'parashu',6,0,108,108,84,2,1,504,203,0);
INSERT INTO `item_weapon` VALUES (20867,'shamash_-1',6,0,0,0,0,2,1,504,136,0);
INSERT INTO `item_weapon` VALUES (20869,'cama._reaver',6,0,108,108,84,2,1,504,182,0);
INSERT INTO `item_weapon` VALUES (20870,'iclamar_+1',6,0,162,162,126,2,1,504,208,0);
INSERT INTO `item_weapon` VALUES (20871,'forefront_labrys',6,0,67,67,52,2,1,504,146,0);
INSERT INTO `item_weapon` VALUES (20872,'ixtab',6,0,188,188,146,2,1,504,245,0);
INSERT INTO `item_weapon` VALUES (20873,'bloodbath_axe',6,0,162,162,126,2,1,504,231,0);
INSERT INTO `item_weapon` VALUES (20874,'razorfury',6,0,215,215,167,2,1,504,259,0);
INSERT INTO `item_weapon` VALUES (20875,'razorfury_+1',6,0,228,228,177,2,1,489,260,0);
INSERT INTO `item_weapon` VALUES (20876,'trunkcleaver',6,0,0,0,0,2,1,504,130,0);
INSERT INTO `item_weapon` VALUES (20877,'iclamar',6,0,54,54,42,2,1,504,143,0);
INSERT INTO `item_weapon` VALUES (20878,'nohkux_axe',6,0,0,0,0,2,1,504,138,0);
INSERT INTO `item_weapon` VALUES (20879,'nohkux_axe_+1',6,0,0,0,0,2,1,489,139,0);
INSERT INTO `item_weapon` VALUES (20880,'apocalypse',7,0,242,242,215,2,1,513,266,0);
INSERT INTO `item_weapon` VALUES (20881,'apocalypse',7,0,242,242,215,2,1,513,266,0);
INSERT INTO `item_weapon` VALUES (20882,'liberator',7,0,242,242,215,2,1,528,263,0);
INSERT INTO `item_weapon` VALUES (20883,'liberator',7,0,242,242,215,2,1,528,263,0);
INSERT INTO `item_weapon` VALUES (20884,'redemption',7,0,242,242,215,2,1,502,255,0);
INSERT INTO `item_weapon` VALUES (20885,'redemption',7,0,242,242,215,2,1,502,255,0);
INSERT INTO `item_weapon` VALUES (20887,'dacnomania',7,0,242,242,188,2,1,528,317,0);
INSERT INTO `item_weapon` VALUES (20889,'misanthropy',7,0,242,242,188,2,1,528,335,0);
INSERT INTO `item_weapon` VALUES (20890,'anguta',7,0,269,269,242,2,1,528,370,0);
INSERT INTO `item_weapon` VALUES (20891,'brutality',7,0,242,242,188,2,1,502,283,0);
INSERT INTO `item_weapon` VALUES (20892,'deathbane',7,0,242,242,188,2,1,528,290,0);
INSERT INTO `item_weapon` VALUES (20893,'shukuyus_scythe',7,0,242,242,188,2,1,480,288,0);
INSERT INTO `item_weapon` VALUES (20894,'deacon_scythe',7,0,242,242,188,2,1,528,317,0);
INSERT INTO `item_weapon` VALUES (20895,'nibiru_sickle',7,0,242,242,188,2,1,501,290,0);
INSERT INTO `item_weapon` VALUES (20896,'blurred_scythe',7,0,242,242,188,2,1,528,274,0);
INSERT INTO `item_weapon` VALUES (20897,'blurred_scythe_+1',7,0,242,242,188,2,2,513,233,0);
INSERT INTO `item_weapon` VALUES (20898,'triska_scythe',7,0,242,242,188,2,1,528,286,0);
INSERT INTO `item_weapon` VALUES (20899,'triska_scythe_+1',7,0,242,242,188,2,1,513,287,0);
INSERT INTO `item_weapon` VALUES (20900,'meekculler',7,0,242,242,188,2,1,528,290,0);
INSERT INTO `item_weapon` VALUES (20901,'inanna',7,0,242,242,188,2,1,550,288,0);
INSERT INTO `item_weapon` VALUES (20903,'home._scythe',7,0,242,242,188,2,1,528,286,0);    -- DMG:286 Delay:528 Scythe skill +242 Parrying skill +242 Magic Accuracy skill +188 Reives: "Save TP"+400 Occasionally attacks twice
INSERT INTO `item_weapon` VALUES (20904,'cronus',7,0,242,242,188,2,1,528,288,0);
INSERT INTO `item_weapon` VALUES (20905,'tajabit',7,0,242,242,188,2,1,528,281,0);
INSERT INTO `item_weapon` VALUES (20906,'vunetshelo',7,0,242,242,188,2,1,528,281,0);
INSERT INTO `item_weapon` VALUES (20907,'iizamal_+2',7,0,242,242,188,2,1,528,258,0);
INSERT INTO `item_weapon` VALUES (20908,'eminent_sickle',7,0,215,215,167,2,1,501,232,0);
INSERT INTO `item_weapon` VALUES (20909,'hoe',7,0,0,0,0,2,1,999,1,0);
INSERT INTO `item_weapon` VALUES (20910,'anaimatos_scythe',7,0,108,108,84,2,1,528,212,0);
INSERT INTO `item_weapon` VALUES (20911,'last_rest',7,0,108,108,84,2,1,501,198,0);
INSERT INTO `item_weapon` VALUES (20912,'umiliati_-1',7,0,0,0,0,2,1,528,143,0);
INSERT INTO `item_weapon` VALUES (20913,'anahera_scythe',7,0,242,242,188,2,1,528,286,0);
INSERT INTO `item_weapon` VALUES (20914,'cama._scythe',7,0,108,108,84,2,1,528,190,0);
INSERT INTO `item_weapon` VALUES (20915,'iizamal_+1',7,0,162,162,126,2,1,528,218,0);
INSERT INTO `item_weapon` VALUES (20916,'forefront_scythe',7,0,67,67,52,2,1,528,152,0);
INSERT INTO `item_weapon` VALUES (20917,'xbalanque',7,0,188,188,146,2,1,528,256,0);
INSERT INTO `item_weapon` VALUES (20918,'dimmet_scythe',7,0,162,162,126,2,1,528,242,0);
INSERT INTO `item_weapon` VALUES (20919,'lacryma_sickle',7,0,220,215,167,2,1,528,271,0);
INSERT INTO `item_weapon` VALUES (20920,'lacryma_sickle_+1',7,0,233,228,177,2,1,513,272,0);
INSERT INTO `item_weapon` VALUES (20921,'fieldrazer_scythe',7,0,0,0,0,2,1,528,135,0);
INSERT INTO `item_weapon` VALUES (20922,'aakab_scythe',7,0,0,0,0,2,1,528,148,0);
INSERT INTO `item_weapon` VALUES (20923,'aakab_scythe_+1',7,0,0,0,0,2,1,513,149,0);
INSERT INTO `item_weapon` VALUES (20924,'iizamal',7,0,54,54,42,2,1,528,153,0);
INSERT INTO `item_weapon` VALUES (20925,'gungnir',8,0,242,242,215,1,1,492,255,0);
INSERT INTO `item_weapon` VALUES (20926,'gungnir',8,0,242,242,215,1,1,492,255,0);
INSERT INTO `item_weapon` VALUES (20927,'ryunohige',8,0,242,242,215,1,1,492,245,0);
INSERT INTO `item_weapon` VALUES (20928,'ryunohige',8,0,242,242,215,1,1,492,245,0);
INSERT INTO `item_weapon` VALUES (20929,'rhongomiant',8,0,242,242,215,1,1,492,250,0);
INSERT INTO `item_weapon` VALUES (20930,'rhongomiant',8,0,242,242,215,1,1,492,250,0);
INSERT INTO `item_weapon` VALUES (20931,'celestial_spear',8,0,0,0,0,1,1,396,1,0);  -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (20932,'habile_mazrak',8,0,242,242,188,1,1,492,300,0);
INSERT INTO `item_weapon` VALUES (20933,'hotengeki',8,0,0,0,0,1,1,492,1,0);
INSERT INTO `item_weapon` VALUES (20935,'trishula',8,0,269,269,228,1,1,492,345,0);
INSERT INTO `item_weapon` VALUES (20936,'koresuke',8,0,242,242,188,1,1,480,271,0);
INSERT INTO `item_weapon` VALUES (20937,'rhomphaia',8,0,242,242,188,1,1,492,268,0);
INSERT INTO `item_weapon` VALUES (20938,'annealed_lance',8,0,242,242,188,1,1,492,303,0);
INSERT INTO `item_weapon` VALUES (20939,'nibiru_lance',8,0,242,242,188,1,1,492,285,0);
INSERT INTO `item_weapon` VALUES (20940,'blurred_lance',8,0,242,242,188,1,1,507,262,0);
INSERT INTO `item_weapon` VALUES (20941,'blurred_lance_+1',8,0,242,242,188,1,2,492,224,0);
INSERT INTO `item_weapon` VALUES (20942,'gae_derg',8,0,242,242,188,1,1,551,298,0);
INSERT INTO `item_weapon` VALUES (20943,'gae_derg_+1',8,0,242,242,188,1,1,540,299,0);
INSERT INTO `item_weapon` VALUES (20944,'pelagos_lance',8,0,242,242,188,1,1,507,275,0);
INSERT INTO `item_weapon` VALUES (20945,'nativus_halberd',8,0,228,228,188,1,1,396,207,0);
INSERT INTO `item_weapon` VALUES (20946,'olyndicus',8,0,242,242,188,1,1,528,277,0);
INSERT INTO `item_weapon` VALUES (20947,'homestead_lance',8,0,242,242,188,1,1,492,266,0); -- DMG:266 Delay:492 Polearm skill +242 Parrying skill +242 Magic Accuracy skill +188 Reives: "Save TP"+400 Occasionally attacks twice
INSERT INTO `item_weapon` VALUES (20948,'areadbhar',8,0,242,242,188,1,1,492,269,0);
INSERT INTO `item_weapon` VALUES (20949,'kumalo',8,0,242,242,188,1,1,492,261,0);
INSERT INTO `item_weapon` VALUES (20950,'terebrokath',8,0,215,215,167,1,1,492,252,0);
INSERT INTO `item_weapon` VALUES (20951,'terebrokath_+1',8,0,228,228,177,1,1,478,253,0);
INSERT INTO `item_weapon` VALUES (20952,'qatsunoci_+2',8,0,242,242,188,1,1,492,240,0);
INSERT INTO `item_weapon` VALUES (20953,'escritorio',8,0,0,0,0,1,1,396,1,0);
INSERT INTO `item_weapon` VALUES (20954,'eminent_lance',8,0,215,215,167,1,1,492,227,0);
INSERT INTO `item_weapon` VALUES (20955,'aigilis_lance',8,0,108,108,84,1,1,492,198,0);
INSERT INTO `item_weapon` VALUES (20956,'sibat',8,0,102,102,84,1,1,396,159,0);
INSERT INTO `item_weapon` VALUES (20957,'concido_course',8,0,108,108,84,1,1,480,193,0);
INSERT INTO `item_weapon` VALUES (20958,'kuakuakait',8,0,188,188,146,1,1,492,239,0);
INSERT INTO `item_weapon` VALUES (20959,'daboya_-1',8,0,0,0,0,1,1,492,133,0);
INSERT INTO `item_weapon` VALUES (20960,'cama._lance',8,0,108,108,84,1,1,492,178,0);
INSERT INTO `item_weapon` VALUES (20961,'qatsunoci_+1',8,0,162,162,126,1,1,492,203,0);
INSERT INTO `item_weapon` VALUES (20962,'forefront_lance',8,0,67,67,52,1,1,492,142,0);
INSERT INTO `item_weapon` VALUES (20963,'upukirex',8,0,242,242,188,1,1,492,266,0);
INSERT INTO `item_weapon` VALUES (20964,'ophidian_trident',8,0,153,153,126,1,1,396,181,0);
INSERT INTO `item_weapon` VALUES (20965,'tlamini',8,0,67,67,52,1,1,492,158,0);
INSERT INTO `item_weapon` VALUES (20966,'coalition_lance',8,0,0,0,0,1,1,492,131,0);
INSERT INTO `item_weapon` VALUES (20967,'qatsunoci',8,0,54,54,42,1,1,492,146,0);
INSERT INTO `item_weapon` VALUES (20968,'chanar_xyston_+1',8,0,0,0,0,1,1,478,141,0);
INSERT INTO `item_weapon` VALUES (20969,'chanar_xyston',8,0,0,0,0,1,1,492,140,0);
INSERT INTO `item_weapon` VALUES (20970,'kikoku',9,0,242,242,215,2,1,210,109,0);
INSERT INTO `item_weapon` VALUES (20971,'kikoku',9,0,242,242,215,2,1,210,109,0);
INSERT INTO `item_weapon` VALUES (20972,'nagi',9,0,242,242,215,2,1,227,113,0);
INSERT INTO `item_weapon` VALUES (20973,'nagi',9,0,242,242,215,2,1,227,113,0);
INSERT INTO `item_weapon` VALUES (20974,'kannagi',9,0,242,242,215,2,1,210,106,0);
INSERT INTO `item_weapon` VALUES (20975,'kannagi',9,0,242,242,215,2,1,210,106,0);
INSERT INTO `item_weapon` VALUES (20977,'heishi_shorinken',9,0,269,269,242,2,1,227,159,0);
INSERT INTO `item_weapon` VALUES (20978,'ochu',9,0,242,242,201,2,1,227,120,0);
INSERT INTO `item_weapon` VALUES (20979,'aizushintogo',9,0,242,242,188,2,1,227,123,0);
INSERT INTO `item_weapon` VALUES (20980,'raicho',9,0,242,242,188,2,1,227,127,0);
INSERT INTO `item_weapon` VALUES (20981,'raicho_+1',9,0,242,242,188,2,1,222,128,0);
INSERT INTO `item_weapon` VALUES (20982,'shuhansadamune',9,0,242,242,188,2,1,222,125,0);
INSERT INTO `item_weapon` VALUES (20983,'mijin',9,0,228,228,215,2,1,190,107,0);
INSERT INTO `item_weapon` VALUES (20984,'kujaku',9,0,242,242,188,2,1,227,118,0);
INSERT INTO `item_weapon` VALUES (20985,'kujaku_+1',9,0,242,242,188,2,2,222,100,0);
INSERT INTO `item_weapon` VALUES (20986,'achiuchikapu',9,0,228,228,215,2,1,180,90,0);
INSERT INTO `item_weapon` VALUES (20987,'tancho',9,0,242,242,188,2,1,232,125,0);
INSERT INTO `item_weapon` VALUES (20988,'tancho_+1',9,0,242,242,188,2,1,227,126,0);
INSERT INTO `item_weapon` VALUES (20989,'izuna',9,0,242,242,188,2,1,237,124,0);
INSERT INTO `item_weapon` VALUES (20990,'jushimatsu',9,0,242,242,188,2,1,227,122,0);
INSERT INTO `item_weapon` VALUES (20991,'chidori',9,0,242,242,188,2,1,227,122,0);
INSERT INTO `item_weapon` VALUES (20992,'taikogane',9,0,188,188,146,2,1,227,110,0);
INSERT INTO `item_weapon` VALUES (20993,'senkutanto',9,0,228,228,215,2,1,185,100,0);      -- DMG:100 Delay:185 Accuracy+27 Evasion+27 Katana skill +228 Parrying skill +228 Magic Accuracy skill +215 Reives: "Save TP"+400 Occasionally attacks twice
INSERT INTO `item_weapon` VALUES (20994,'shigi',9,0,228,228,215,2,1,190,98,0);
INSERT INTO `item_weapon` VALUES (20995,'isuka',9,0,242,242,188,2,1,227,117,0);
INSERT INTO `item_weapon` VALUES (20996,'kannakiri_+2',9,0,242,242,188,2,1,227,111,0);
INSERT INTO `item_weapon` VALUES (20997,'raimitsukane',9,0,242,242,188,2,1,227,122,0);
INSERT INTO `item_weapon` VALUES (20998,'kaitsuburi',9,0,203,203,167,2,1,190,88,0);
INSERT INTO `item_weapon` VALUES (20999,'habukatana',9,0,108,108,84,2,1,227,88,0);
INSERT INTO `item_weapon` VALUES (21000,'magorokuhocho',9,0,108,108,84,2,1,227,91,0);
INSERT INTO `item_weapon` VALUES (21001,'kasasagi_-1',9,0,0,0,0,2,1,227,55,0);
INSERT INTO `item_weapon` VALUES (21003,'cama._katana',9,0,108,108,84,2,1,227,81,0);
INSERT INTO `item_weapon` VALUES (21004,'kannakiri_+1',9,0,162,162,126,2,1,227,94,0);
INSERT INTO `item_weapon` VALUES (21005,'kiji',9,0,153,153,144,2,1,190,87,0);
INSERT INTO `item_weapon` VALUES (21006,'pamun',9,0,203,203,167,2,1,242,124,0);
INSERT INTO `item_weapon` VALUES (21007,'pamun_+1',9,0,215,215,177,2,1,234,125,0);
INSERT INTO `item_weapon` VALUES (21008,'kotekirigo',9,0,0,0,0,2,1,227,54,0);
INSERT INTO `item_weapon` VALUES (21009,'nakajimarai',9,0,0,0,0,2,1,232,52,0);
INSERT INTO `item_weapon` VALUES (21010,'nakajimarai_+1',9,0,0,0,0,2,1,227,53,0);
INSERT INTO `item_weapon` VALUES (21011,'enju',9,0,0,0,0,2,1,227,55,0);
INSERT INTO `item_weapon` VALUES (21012,'enju_+1',9,0,0,0,0,2,1,222,56,0);
INSERT INTO `item_weapon` VALUES (21013,'kannakiri',9,0,54,54,42,2,1,227,58,0);
INSERT INTO `item_weapon` VALUES (21014,'ichijintanto',9,0,63,63,60,2,1,190,56,0);
INSERT INTO `item_weapon` VALUES (21015,'amanomurakumo',10,0,242,242,215,2,1,437,227,0);
INSERT INTO `item_weapon` VALUES (21016,'amanomurakumo',10,0,242,242,215,2,1,437,227,0);
INSERT INTO `item_weapon` VALUES (21017,'kogarasumaru',10,0,242,242,215,2,1,450,224,0);
INSERT INTO `item_weapon` VALUES (21018,'kogarasumaru',10,0,242,242,215,2,1,450,224,0);
INSERT INTO `item_weapon` VALUES (21019,'masamune',10,0,242,242,215,2,1,437,222,0);
INSERT INTO `item_weapon` VALUES (21020,'masamune',10,0,242,242,215,2,1,437,222,0);
INSERT INTO `item_weapon` VALUES (21021,'umaru',10,0,242,242,188,2,1,450,262,0);
INSERT INTO `item_weapon` VALUES (21022,'shishio',10,0,242,242,188,2,1,464,296,0);
INSERT INTO `item_weapon` VALUES (21024,'ohakari',10,0,0,0,0,2,1,450,1,0);  -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21025,'dojikiri_yasutsuna',10,0,269,269,228,2,1,450,315,0);
INSERT INTO `item_weapon` VALUES (21026,'himetsuruichimonji',10,0,242,242,188,2,1,437,228,0);
INSERT INTO `item_weapon` VALUES (21027,'ichigohitofuri',10,0,242,242,188,2,1,450,242,0);
INSERT INTO `item_weapon` VALUES (21028,'deacon_blade',10,0,242,242,188,2,1,494,296,0);
INSERT INTO `item_weapon` VALUES (21029,'norifusa',10,0,228,228,188,2,3,450,169,0);
INSERT INTO `item_weapon` VALUES (21030,'norifusa_+1',10,0,228,228,188,2,3,437,170,0);
INSERT INTO `item_weapon` VALUES (21031,'sensui',10,0,242,242,188,2,1,450,255,0);
INSERT INTO `item_weapon` VALUES (21032,'kunitsuna',10,0,242,242,188,2,1,450,241,0);
INSERT INTO `item_weapon` VALUES (21033,'kunitsuna_+1',10,0,242,242,188,2,2,437,205,0);
INSERT INTO `item_weapon` VALUES (21034,'kunimune',10,0,242,242,188,2,1,450,243,0);
INSERT INTO `item_weapon` VALUES (21035,'kunimune_+1',10,0,242,242,188,2,1,437,244,0);
INSERT INTO `item_weapon` VALUES (21036,'atakigiri',10,0,242,242,188,2,1,480,258,0);
INSERT INTO `item_weapon` VALUES (21037,'nenekirimaru',10,0,242,242,188,2,1,484,254,0);
INSERT INTO `item_weapon` VALUES (21038,'senkuto',10,0,228,228,188,2,1,420,227,0);        -- DMG:227 Delay:420 Accuracy+27 Great Katana skill +228 Parrying skill +228 Magic Accuracy skill +188 Reives: "Save TP"+400 Occasionally attacks twice
INSERT INTO `item_weapon` VALUES (21039,'kurikaranotachi',10,0,242,242,188,2,1,450,251,0);
INSERT INTO `item_weapon` VALUES (21040,'shokudaikiri',10,0,242,242,188,2,1,450,238,0);
INSERT INTO `item_weapon` VALUES (21041,'sukezane',10,0,215,215,167,2,1,450,231,0);
INSERT INTO `item_weapon` VALUES (21042,'sukezane_+1',10,0,228,228,177,2,1,437,232,0);
INSERT INTO `item_weapon` VALUES (21043,'shichishito_+2',10,0,242,242,188,2,1,450,220,0);
INSERT INTO `item_weapon` VALUES (21044,'ichimonji-yofusa',10,0,215,215,167,2,1,450,208,0);
INSERT INTO `item_weapon` VALUES (21045,'bukyoku',10,0,108,108,84,2,1,450,168,0);
INSERT INTO `item_weapon` VALUES (21046,'kiikanemitsu',10,0,102,102,84,2,1,420,169,0);
INSERT INTO `item_weapon` VALUES (21047,'azukinagamitsu',10,0,188,188,146,2,1,450,218,0);
INSERT INTO `item_weapon` VALUES (21048,'torigashira_-1',10,0,0,0,0,2,1,450,117,0);
INSERT INTO `item_weapon` VALUES (21049,'anahera_blade',10,0,242,242,188,2,1,494,260,0);
INSERT INTO `item_weapon` VALUES (21050,'cama._tachi',10,0,108,108,84,2,1,450,162,0);
INSERT INTO `item_weapon` VALUES (21051,'shichishito_+1',10,0,162,162,126,2,1,450,185,0);
INSERT INTO `item_weapon` VALUES (21052,'tsurumaru',10,0,242,242,188,2,1,450,243,0);
INSERT INTO `item_weapon` VALUES (21053,'uguisumaru',10,0,153,153,188,2,1,420,192,0);
INSERT INTO `item_weapon` VALUES (21054,'suijingiri_km',10,0,67,67,52,2,1,450,144,0);
INSERT INTO `item_weapon` VALUES (21055,'kashiwadachi',10,0,0,0,0,2,1,420,113,0);
INSERT INTO `item_weapon` VALUES (21056,'tomonari',10,0,0,0,0,2,1,420,118,0);
INSERT INTO `item_weapon` VALUES (21057,'tomonari_+1',10,0,0,0,0,2,1,407,119,0);
INSERT INTO `item_weapon` VALUES (21058,'shichishito',10,0,54,54,42,2,1,450,126,0);
INSERT INTO `item_weapon` VALUES (21059,'ichijinto',10,0,63,63,52,2,1,420,121,0);
INSERT INTO `item_weapon` VALUES (21060,'mjollnir',11,0,242,242,228,3,1,308,160,0);
INSERT INTO `item_weapon` VALUES (21061,'mjollnir',11,0,242,242,228,3,1,308,160,0);
INSERT INTO `item_weapon` VALUES (21062,'yagrush',11,0,242,242,228,3,1,267,133,0);
INSERT INTO `item_weapon` VALUES (21063,'yagrush',11,0,242,242,228,3,1,267,133,0);
INSERT INTO `item_weapon` VALUES (21064,'gambanteinn',11,0,242,242,228,3,1,300,152,0);
INSERT INTO `item_weapon` VALUES (21065,'gambanteinn',11,0,242,242,228,3,1,300,152,0);
INSERT INTO `item_weapon` VALUES (21066,'trial_wand',11,0,108,108,102,3,1,280,98,300);
INSERT INTO `item_weapon` VALUES (21067,'nodal_wand',11,0,242,242,228,3,1,280,129,0);
INSERT INTO `item_weapon` VALUES (21068,'nodal_wand',11,0,242,242,228,3,1,280,131,0);
INSERT INTO `item_weapon` VALUES (21069,'nodal_wand',11,0,242,242,228,3,1,280,133,0);
INSERT INTO `item_weapon` VALUES (21070,'idris',11,0,242,242,228,3,1,280,139,0);
INSERT INTO `item_weapon` VALUES (21071,'cath_palug_hammer',11,0,242,242,242,3,1,300,212,0);
INSERT INTO `item_weapon` VALUES (21072,'gada',11,0,242,242,215,3,1,217,118,0);
INSERT INTO `item_weapon` VALUES (21073,'izcalli',11,0,242,242,201,3,1,324,209,0);
INSERT INTO `item_weapon` VALUES (21074,'kupo_rod',11,0,0,0,0,3,1,288,1,0);
INSERT INTO `item_weapon` VALUES (21075,'septoptic',11,0,242,242,215,3,1,217,130,0);
INSERT INTO `item_weapon` VALUES (21076,'septoptic_+1',11,0,242,242,215,3,1,210,131,0);
INSERT INTO `item_weapon` VALUES (21077,'mjollnir',11,0,269,269,255,3,1,308,217,0);
INSERT INTO `item_weapon` VALUES (21078,'yagrush',11,0,269,269,255,3,1,267,167,0);
INSERT INTO `item_weapon` VALUES (21079,'gambanteinn',11,0,269,269,255,3,1,300,212,0);
INSERT INTO `item_weapon` VALUES (21080,'idris',11,0,269,269,255,3,1,280,175,0);
INSERT INTO `item_weapon` VALUES (21082,'tishtrya',11,0,269,269,255,3,1,264,185,0);
INSERT INTO `item_weapon` VALUES (21083,'sucellus',11,0,242,242,215,3,1,288,165,0);
INSERT INTO `item_weapon` VALUES (21084,'queller_rod',11,0,242,242,215,3,1,320,173,0);
INSERT INTO `item_weapon` VALUES (21085,'solstice',11,0,242,242,215,3,1,288,156,0);
INSERT INTO `item_weapon` VALUES (21086,'heartstopper',11,0,0,0,0,3,1,288,1,0);
INSERT INTO `item_weapon` VALUES (21087,'heartstopper_+1',11,0,0,0,0,3,1,280,2,0);
INSERT INTO `item_weapon` VALUES (21088,'divinity',11,0,228,228,201,3,1,340,187,0);
INSERT INTO `item_weapon` VALUES (21089,'rubicundity',11,0,242,242,215,3,1,288,160,0);
INSERT INTO `item_weapon` VALUES (21090,'loxotic_mace',11,0,242,242,188,3,1,340,189,0);
INSERT INTO `item_weapon` VALUES (21091,'loxotic_mace_+1',11,0,242,242,188,3,1,334,190,0);
INSERT INTO `item_weapon` VALUES (21092,'nibiru_cudgel',11,0,242,242,215,3,1,216,123,0);
INSERT INTO `item_weapon` VALUES (21093,'blurred_rod',11,0,242,242,215,3,1,288,175,0);
INSERT INTO `item_weapon` VALUES (21094,'blurred_rod_+1',11,0,242,242,215,3,2,280,149,0);
INSERT INTO `item_weapon` VALUES (21095,'heartbeater',11,0,0,0,0,3,1,264,1,0);
INSERT INTO `item_weapon` VALUES (21096,'heartbeater_+1',11,0,0,0,0,3,1,257,2,0);
INSERT INTO `item_weapon` VALUES (21097,'leafkin_bopper',11,0,0,0,0,3,1,288,1,0);
INSERT INTO `item_weapon` VALUES (21098,'leafkin_bopper_+1',11,0,0,0,0,3,1,280,2,0);
INSERT INTO `item_weapon` VALUES (21099,'magesmasher',11,0,242,242,188,3,1,324,174,0);
INSERT INTO `item_weapon` VALUES (21100,'magesmasher_+1',11,0,242,242,188,3,1,315,175,0);
INSERT INTO `item_weapon` VALUES (21101,'herkuleskeule',11,0,242,242,188,3,1,340,184,0);
INSERT INTO `item_weapon` VALUES (21102,'mafic_cudgel',11,0,228,228,188,3,1,278,142,0);
INSERT INTO `item_weapon` VALUES (21103,'vadose_rod',11,0,242,242,215,3,1,288,156,0);
INSERT INTO `item_weapon` VALUES (21104,'eosuchus_club',11,0,242,242,215,3,1,264,130,0);
INSERT INTO `item_weapon` VALUES (21105,'nehushtan',11,0,228,228,188,3,1,352,184,0);
INSERT INTO `item_weapon` VALUES (21107,'kyuka_uchiwa',11,0,0,0,0,3,1,216,1,0);
INSERT INTO `item_weapon` VALUES (21108,'kyuka_uchiwa_+1',11,0,0,0,0,3,1,210,2,0);
INSERT INTO `item_weapon` VALUES (21109,'homestead_wand',11,0,242,242,215,3,1,216,117,0); -- DMG:117 Delay:216 INT+6 MND+6 "Magic Atk. Bonus"+16 Magic Damage+124 Club skill +242 Parrying skill +242 Magic Accuracy skill +215 Reives: "Save TP"+400 Occasionally attacks twice
INSERT INTO `item_weapon` VALUES (21110,'sindri',11,0,228,228,188,3,1,324,175,0);
INSERT INTO `item_weapon` VALUES (21111,'bolelabunga',11,0,242,242,215,3,1,216,100,0);
INSERT INTO `item_weapon` VALUES (21112,'gabaxorea',11,0,242,242,215,3,1,216,112,0);
INSERT INTO `item_weapon` VALUES (21113,'p._sprig._club',11,0,0,0,0,3,1,288,1,0);
INSERT INTO `item_weapon` VALUES (21114,'r._sprig._club',11,0,0,0,0,3,1,288,1,0);
INSERT INTO `item_weapon` VALUES (21115,'aedold_+2',11,0,228,228,188,3,1,300,147,0);
INSERT INTO `item_weapon` VALUES (21116,'cagliostros_rod',11,0,242,242,215,3,1,288,156,0);
INSERT INTO `item_weapon` VALUES (21117,'tsukubaneita',11,0,0,0,0,3,1,264,2,0);
INSERT INTO `item_weapon` VALUES (21118,'g._spriggan_club',11,0,0,0,0,3,1,288,1,0);
INSERT INTO `item_weapon` VALUES (21119,'eminent_wand',11,0,215,215,191,3,1,288,134,0);
INSERT INTO `item_weapon` VALUES (21120,'patriarch_cane',11,0,108,108,96,3,1,288,116,0);
INSERT INTO `item_weapon` VALUES (21121,'rose_couverte_-1',11,0,0,0,0,3,1,310,76,0);
INSERT INTO `item_weapon` VALUES (21122,'mesyohi_rod',11,0,242,242,215,3,1,288,125,0);
INSERT INTO `item_weapon` VALUES (21123,'cama._wand',11,0,108,108,96,3,1,264,95,0);
INSERT INTO `item_weapon` VALUES (21124,'dowsers_wand',11,0,108,108,96,3,1,216,87,0);
INSERT INTO `item_weapon` VALUES (21125,'tamaxchi',11,0,188,188,167,3,1,216,88,0);
INSERT INTO `item_weapon` VALUES (21126,'aedold_+1',11,0,153,153,126,3,1,300,123,0);
INSERT INTO `item_weapon` VALUES (21127,'forefront_wand',11,0,67,67,60,3,1,216,62,0);
INSERT INTO `item_weapon` VALUES (21128,'mondaha_cudgel',11,0,153,153,126,3,1,340,130,0);
INSERT INTO `item_weapon` VALUES (21129,'sharur',11,0,203,203,167,3,1,340,174,0);
INSERT INTO `item_weapon` VALUES (21130,'sharur_+1',11,0,215,215,177,3,1,334,175,0);
INSERT INTO `item_weapon` VALUES (21131,'coalition_rod',11,0,0,0,0,3,1,264,59,0);
INSERT INTO `item_weapon` VALUES (21132,'aedold',11,0,51,51,42,3,1,300,86,0);
INSERT INTO `item_weapon` VALUES (21133,'sasah_wand_+1',11,0,0,0,0,3,1,210,51,0);
INSERT INTO `item_weapon` VALUES (21134,'sasah_wand',11,0,0,0,0,3,1,216,50,0);
INSERT INTO `item_weapon` VALUES (21135,'claustrum',12,0,242,242,215,3,1,390,202,0);
INSERT INTO `item_weapon` VALUES (21136,'claustrum',12,0,242,242,215,3,1,390,202,0);
INSERT INTO `item_weapon` VALUES (21137,'tupsimati',12,0,242,242,255,3,1,402,200,0);
INSERT INTO `item_weapon` VALUES (21138,'tupsimati',12,0,242,242,255,3,1,402,200,0);
INSERT INTO `item_weapon` VALUES (21139,'laevateinn',12,0,242,242,255,3,1,402,200,0);
INSERT INTO `item_weapon` VALUES (21140,'laevateinn',12,0,242,242,255,3,1,402,200,0);
INSERT INTO `item_weapon` VALUES (21141,'nirvana',12,0,242,242,255,3,1,402,200,0);
INSERT INTO `item_weapon` VALUES (21142,'nirvana',12,0,242,242,255,3,1,402,200,0);
INSERT INTO `item_weapon` VALUES (21143,'hvergelmir',12,0,242,242,255,3,1,390,198,0);
INSERT INTO `item_weapon` VALUES (21144,'hvergelmir',12,0,242,242,255,3,1,390,198,0);
INSERT INTO `item_weapon` VALUES (21145,'exemplar',12,0,242,242,228,3,1,366,104,0);
INSERT INTO `item_weapon` VALUES (21147,'khatvanga',12,0,269,269,269,3,1,402,268,0);
INSERT INTO `item_weapon` VALUES (21148,'serenity',12,0,242,242,228,3,1,366,190,0);
INSERT INTO `item_weapon` VALUES (21149,'espiritus',12,0,242,242,188,3,1,402,217,0);
INSERT INTO `item_weapon` VALUES (21150,'akademos',12,0,242,242,228,3,1,366,198,0);
INSERT INTO `item_weapon` VALUES (21151,'lathi',12,0,242,242,228,3,1,366,198,0);
INSERT INTO `item_weapon` VALUES (21152,'reikikon',12,0,242,242,228,3,1,402,242,0);
INSERT INTO `item_weapon` VALUES (21153,'malice_masher',12,0,0,0,0,3,1,366,1,0);
INSERT INTO `item_weapon` VALUES (21154,'malice_masher_+1',12,0,0,0,0,3,1,356,2,0);
INSERT INTO `item_weapon` VALUES (21155,'marquetry_staff',12,0,242,242,188,3,1,402,217,0);
INSERT INTO `item_weapon` VALUES (21156,'nibiru_staff',12,0,242,242,228,3,1,366,208,0);
INSERT INTO `item_weapon` VALUES (21157,'blurred_staff',12,0,242,242,228,3,1,412,217,0);
INSERT INTO `item_weapon` VALUES (21158,'blurred_staff_+1',12,0,242,242,228,3,2,399,184,0);
INSERT INTO `item_weapon` VALUES (21159,'marin_staff',12,0,242,242,228,3,1,366,198,0);
INSERT INTO `item_weapon` VALUES (21160,'marin_staff_+1',12,0,242,242,228,3,1,356,199,0);
INSERT INTO `item_weapon` VALUES (21161,'mindmelter',12,0,242,242,228,3,1,412,223,0);
INSERT INTO `item_weapon` VALUES (21162,'pouwhenua',12,0,242,242,188,3,1,402,215,0);
INSERT INTO `item_weapon` VALUES (21163,'pouwhenua_+1',12,0,242,242,188,3,1,390,216,0);
INSERT INTO `item_weapon` VALUES (21164,'ababinili',12,0,242,242,228,3,1,366,198,0);
INSERT INTO `item_weapon` VALUES (21165,'ababinili_+1',12,0,242,242,228,3,1,356,199,0);
INSERT INTO `item_weapon` VALUES (21166,'staccato_staff',12,0,242,242,228,3,1,366,198,0);
INSERT INTO `item_weapon` VALUES (21167,'frazil_staff',12,0,242,242,188,3,1,366,190,0);
INSERT INTO `item_weapon` VALUES (21168,'ungeri_staff',12,0,242,242,188,3,1,412,220,0);
INSERT INTO `item_weapon` VALUES (21169,'keraunos',12,0,242,242,228,3,1,435,228,0);
INSERT INTO `item_weapon` VALUES (21170,'nilgal_pole',12,0,242,242,188,3,1,412,223,0);
INSERT INTO `item_weapon` VALUES (21171,'homestead_staff',12,0,242,242,228,3,1,366,198,0); -- DMG:198 Delay:366 INT+12 MND+12 "Magic Atk. Bonus"+28 Magic Damage+217 Staff skill +242 Parrying skill +242 Magic Accuracy skill +228 Reives: Magic Accuracy+16 "Magic Atk. Bonus"+73
INSERT INTO `item_weapon` VALUES (21172,'home._scepter',12,0,242,242,188,3,1,402,217,0);  -- DMG:217 Delay:402 MP+88 Staff skill +242 Parrying skill +242 Magic Accuracy skill +188 Reives: Avatar: Magic Accuracy+50 "Regain"+100
INSERT INTO `item_weapon` VALUES (21173,'kaladanda',12,0,242,242,228,3,1,366,204,0);
INSERT INTO `item_weapon` VALUES (21174,'gridarvor',12,0,242,242,188,3,1,366,204,0);
INSERT INTO `item_weapon` VALUES (21175,'coeus',12,0,242,242,228,3,1,366,204,0);
INSERT INTO `item_weapon` VALUES (21176,'ngqoqwanb',12,0,242,242,228,3,1,402,217,0);
INSERT INTO `item_weapon` VALUES (21177,'twebuliij',12,0,242,242,228,3,1,366,193,0);
INSERT INTO `item_weapon` VALUES (21178,'tumafyrig',12,0,242,242,188,3,1,366,193,0);
INSERT INTO `item_weapon` VALUES (21179,'lehbrailg_+2',12,0,242,242,228,3,1,366,179,0);
INSERT INTO `item_weapon` VALUES (21180,'uffrat_+2',12,0,242,242,18,3,1,402,196,0);
INSERT INTO `item_weapon` VALUES (21181,'venabulum',12,0,242,242,228,3,1,366,198,0);
INSERT INTO `item_weapon` VALUES (21182,'eminent_staff',12,0,215,215,203,3,1,366,170,0);
INSERT INTO `item_weapon` VALUES (21183,'eminent_pole',12,0,215,215,167,3,1,402,186,0);
INSERT INTO `item_weapon` VALUES (21184,'surma_staff',12,0,108,108,85,3,1,413,166,0);
INSERT INTO `item_weapon` VALUES (21185,'boonwell_staff',12,0,108,108,102,3,1,402,161,0);
INSERT INTO `item_weapon` VALUES (21186,'baqil_staff',12,0,188,188,177,3,1,402,195,0);
INSERT INTO `item_weapon` VALUES (21187,'paikea_-1',12,0,0,0,0,3,1,402,98,0);
INSERT INTO `item_weapon` VALUES (21188,'cama._staff',12,0,108,108,102,3,1,366,132,0);
INSERT INTO `item_weapon` VALUES (21189,'cama._pole',12,0,108,108,84,3,1,366,132,0);
INSERT INTO `item_weapon` VALUES (21191,'voay_staff_-1',12,0,54,54,51,3,1,412,143,0);
INSERT INTO `item_weapon` VALUES (21192,'voay_staff',12,0,81,81,81,3,1,412,154,0);
INSERT INTO `item_weapon` VALUES (21193,'voay_staff_+1',12,0,94,94,89,3,1,402,160,0);
INSERT INTO `item_weapon` VALUES (21194,'lehbrailg_+1',12,0,162,162,153,3,1,366,166,0);
INSERT INTO `item_weapon` VALUES (21195,'uffrat_+1',12,0,162,162,126,3,1,402,166,0);
INSERT INTO `item_weapon` VALUES (21196,'forefront_staff',12,0,67,67,63,3,1,366,106,0);
INSERT INTO `item_weapon` VALUES (21197,'forefront_scepter',12,0,67,67,52,3,1,402,106,0);
INSERT INTO `item_weapon` VALUES (21198,'soothsayer_staff',12,0,162,162,153,3,1,366,145,0);
INSERT INTO `item_weapon` VALUES (21199,'yaskomos_pole',12,0,162,162,126,3,1,402,150,0);
INSERT INTO `item_weapon` VALUES (21200,'atinian_staff',12,0,215,215,203,3,1,366,157,0);
INSERT INTO `item_weapon` VALUES (21201,'atinian_staff_+1',12,0,228,228,215,3,1,356,158,0);
INSERT INTO `item_weapon` VALUES (21202,'balsam_staff',12,0,215,215,167,3,1,366,157,0);
INSERT INTO `item_weapon` VALUES (21203,'astralwatcher',12,0,228,228,177,3,1,356,158,0);
INSERT INTO `item_weapon` VALUES (21204,'sortilevel_staff',12,0,0,0,0,3,1,366,97,0);
INSERT INTO `item_weapon` VALUES (21205,'avitap_pole',12,0,0,0,0,3,1,402,94,0);
INSERT INTO `item_weapon` VALUES (21206,'hemolele_staff',12,0,0,0,0,3,1,366,85,0);
INSERT INTO `item_weapon` VALUES (21207,'hemolele_staff_+1',12,0,0,0,0,3,1,356,86,0);
INSERT INTO `item_weapon` VALUES (21208,'lehbrailg',12,0,54,54,51,3,1,366,96,0);
INSERT INTO `item_weapon` VALUES (21209,'uffrat',12,0,54,54,42,3,1,402,96,0);
INSERT INTO `item_weapon` VALUES (21210,'yoichinoyumi',25,4,242,0,0,1,1,524,223,0);
INSERT INTO `item_weapon` VALUES (21211,'yoichinoyumi',25,4,242,0,0,1,1,524,223,0);
INSERT INTO `item_weapon` VALUES (21212,'gandiva',25,4,242,0,0,1,1,490,206,0);
INSERT INTO `item_weapon` VALUES (21213,'gandiva',25,4,242,0,0,1,1,490,206,0);
INSERT INTO `item_weapon` VALUES (21214,'nobility',25,4,242,0,0,1,1,600,274,0);
INSERT INTO `item_weapon` VALUES (21215,'vijaya_bow',25,4,242,0,0,1,1,540,258,0);
INSERT INTO `item_weapon` VALUES (21216,'nibiru_bow',25,4,242,0,0,1,1,600,274,0);
INSERT INTO `item_weapon` VALUES (21217,'blurred_bow',25,4,242,0,0,1,1,540,265,0);
INSERT INTO `item_weapon` VALUES (21218,'blurred_bow_+1',25,4,242,0,0,1,1,524,266,0);
INSERT INTO `item_weapon` VALUES (21219,'paloma_bow',25,4,242,0,0,1,1,490,219,0);
INSERT INTO `item_weapon` VALUES (21220,'paloma_bow_+1',25,4,242,0,0,1,1,480,220,0);
INSERT INTO `item_weapon` VALUES (21221,'brahmastra',25,4,242,0,0,1,1,600,261,0);
INSERT INTO `item_weapon` VALUES (21222,'mengado',25,0,228,0,0,1,1,300,147,0);
INSERT INTO `item_weapon` VALUES (21223,'mengado_+1',25,0,228,0,0,1,1,291,148,0);
INSERT INTO `item_weapon` VALUES (21224,'phaosphaelia',25,4,242,0,0,1,1,735,279,0);
INSERT INTO `item_weapon` VALUES (21226,'homestead_bow',25,4,242,0,0,1,1,540,238,0);      -- DMG:238 Delay:540 Archery skill +242 Reives: "Save TP"+400 "TP Bonus"+1000
INSERT INTO `item_weapon` VALUES (21227,'hangaku-no-yumi',25,4,242,0,0,1,1,600,251,0);
INSERT INTO `item_weapon` VALUES (21228,'falubeza',25,4,242,0,0,1,1,540,243,0);
INSERT INTO `item_weapon` VALUES (21229,'cibitshavore',25,4,242,0,0,1,1,600,261,0);
INSERT INTO `item_weapon` VALUES (21230,'bocluamni_+2',25,4,242,0,0,1,1,540,216,0);
INSERT INTO `item_weapon` VALUES (21231,'eminent_bow',25,4,215,0,0,1,1,720,263,0);
INSERT INTO `item_weapon` VALUES (21232,'phulax_bow',25,0,102,0,0,1,1,360,126,0);
INSERT INTO `item_weapon` VALUES (21233,'ajjub_bow',25,4,188,0,0,1,1,540,214,0);
INSERT INTO `item_weapon` VALUES (21234,'circinae_-1',25,4,0,0,0,1,1,524,110,0);
INSERT INTO `item_weapon` VALUES (21235,'cama._bow',25,4,108,0,0,1,1,540,159,0);
INSERT INTO `item_weapon` VALUES (21236,'bocluamni_+1',25,4,162,0,0,1,1,540,181,0);
INSERT INTO `item_weapon` VALUES (21237,'forefront_bow',25,4,67,0,0,1,1,540,126,0);
INSERT INTO `item_weapon` VALUES (21238,'speleogen_bow',25,4,162,0,0,1,1,600,221,0);
INSERT INTO `item_weapon` VALUES (21239,'echidnas_bow',25,4,215,0,0,1,1,600,248,0);
INSERT INTO `item_weapon` VALUES (21240,'echidnas_bow_+1',25,4,228,0,0,1,1,582,249,0);
INSERT INTO `item_weapon` VALUES (21241,'coalition_bow',25,4,0,0,0,1,1,540,102,0);
INSERT INTO `item_weapon` VALUES (21242,'bocluamni',25,4,54,0,0,1,1,540,121,0);
INSERT INTO `item_weapon` VALUES (21243,'ahkormaar_bow',25,4,0,0,0,1,1,540,103,0);
INSERT INTO `item_weapon` VALUES (21244,'ahkormaar_bow_+1',25,4,0,0,0,1,1,524,104,0);
INSERT INTO `item_weapon` VALUES (21245,'guglielmos_bow',26,0,0,0,0,1,1,216,30,0);
INSERT INTO `item_weapon` VALUES (21246,'gastraphetes',26,0,242,0,0,1,1,432,93,0);
INSERT INTO `item_weapon` VALUES (21247,'gastraphetes',26,0,242,0,0,1,1,432,93,0);
INSERT INTO `item_weapon` VALUES (21248,'home._bowgun',26,0,242,0,0,1,1,432,135,0);       -- DMG:135 Delay:432 Marksmanship skill +242 Reives: "Save TP"+400 "TP Bonus"+1000
INSERT INTO `item_weapon` VALUES (21249,'iqonde_crossbow',26,0,215,0,0,1,1,288,98,0);
INSERT INTO `item_weapon` VALUES (21250,'iqonde_cross._+1',26,0,215,0,0,1,1,280,99,0);
INSERT INTO `item_weapon` VALUES (21251,'em._crossbow',26,0,215,0,0,1,1,288,88,0);
INSERT INTO `item_weapon` VALUES (21252,'one-eyed',26,0,102,0,0,1,1,216,60,0);
INSERT INTO `item_weapon` VALUES (21253,'atetepeyorg',26,0,188,0,0,1,1,432,121,0);
INSERT INTO `item_weapon` VALUES (21254,'cama._bowgun',26,0,108,0,0,1,1,432,90,0);
INSERT INTO `item_weapon` VALUES (21255,'forefront_bowgun',26,0,67,0,0,1,1,432,72,0);
INSERT INTO `item_weapon` VALUES (21256,'illapa',26,0,242,0,0,1,1,432,135,0);
INSERT INTO `item_weapon` VALUES (21257,'zoquittihuitz',26,0,67,0,0,1,1,432,90,0);
INSERT INTO `item_weapon` VALUES (21258,'malayo_crossbow',26,0,0,0,0,1,1,288,45,0);
INSERT INTO `item_weapon` VALUES (21259,'malayo_crossbow_+1',26,0,0,0,0,1,1,280,46,0);
INSERT INTO `item_weapon` VALUES (21260,'annihilator',26,1,242,0,0,1,1,582,105,0);
INSERT INTO `item_weapon` VALUES (21261,'annihilator',26,1,242,0,0,1,1,582,105,0);
INSERT INTO `item_weapon` VALUES (21262,'death_penalty',26,1,242,0,0,1,1,480,83,0);
INSERT INTO `item_weapon` VALUES (21263,'death_penalty',26,1,242,0,0,1,1,480,83,0);
INSERT INTO `item_weapon` VALUES (21264,'armageddon',26,1,242,0,0,1,1,582,103,0);
INSERT INTO `item_weapon` VALUES (21265,'armageddon',26,1,242,0,0,1,1,582,103,0);
INSERT INTO `item_weapon` VALUES (21266,'gastraphetes',26,0,269,0,0,1,1,432,176,0);
INSERT INTO `item_weapon` VALUES (21267,'annihilator',26,1,269,0,0,1,1,582,143,0);
INSERT INTO `item_weapon` VALUES (21268,'death_penalty',26,1,269,0,0,1,1,480,101,0);
INSERT INTO `item_weapon` VALUES (21269,'armageddon',26,1,269,0,0,1,1,582,143,0);
INSERT INTO `item_weapon` VALUES (21272,'troll_gun',26,1,0,0,0,1,1,600,1,0);              -- DMG:1 Delay:600
INSERT INTO `item_weapon` VALUES (21273,'nibiru_gun',26,1,242,0,0,1,1,600,119,0);
INSERT INTO `item_weapon` VALUES (21274,'donar_gun',26,1,228,0,0,1,1,548,103,0);
INSERT INTO `item_weapon` VALUES (21275,'homestead_gun',26,1,242,0,0,1,1,600,130,0);      -- DMG:130 Delay:600 Marksmanship skill +242 Reives: "Save TP"+400 "TP Bonus"+1000
INSERT INTO `item_weapon` VALUES (21276,'pulfanxa',26,1,242,0,0,1,1,600,108,0);
INSERT INTO `item_weapon` VALUES (21277,'lionsquall',26,1,242,0,0,1,1,600,116,0);
INSERT INTO `item_weapon` VALUES (21278,'deathlocke',26,1,242,0,0,1,1,480,82,0);
INSERT INTO `item_weapon` VALUES (21279,'hgafircian_+2',26,1,242,0,0,1,1,660,113,0);
INSERT INTO `item_weapon` VALUES (21280,'decazoom_mk-xi',26,1,0,0,0,1,1,600,1,0);
INSERT INTO `item_weapon` VALUES (21281,'eminent_gun',26,1,215,0,0,1,1,600,97,0);
INSERT INTO `item_weapon` VALUES (21282,'qasama_hexagun',26,1,108,0,0,1,1,480,50,0);
INSERT INTO `item_weapon` VALUES (21283,'mollfrith_-1',26,1,0,0,0,1,1,600,59,0);
INSERT INTO `item_weapon` VALUES (21284,'vanir_gun',26,1,242,0,0,1,1,600,113,0);
INSERT INTO `item_weapon` VALUES (21285,'cama._gun',26,1,108,0,0,1,1,600,75,0);
INSERT INTO `item_weapon` VALUES (21286,'hgafircian_+1',26,1,162,0,0,1,1,660,95,0);
INSERT INTO `item_weapon` VALUES (21287,'forefront_gun',26,1,67,0,0,1,1,600,60,0);
INSERT INTO `item_weapon` VALUES (21288,'surefire_arquebus',26,1,162,0,0,1,1,600,96,0);
INSERT INTO `item_weapon` VALUES (21289,'donderbuss',26,1,215,0,0,1,1,600,107,0);
INSERT INTO `item_weapon` VALUES (21290,'donderbuss_+1',26,1,228,0,0,1,1,582,108,0);
INSERT INTO `item_weapon` VALUES (21291,'shadeshot_gun',26,1,0,0,0,1,1,600,63,0);
INSERT INTO `item_weapon` VALUES (21292,'bandeiras_gun',26,1,0,0,0,1,1,600,64,0);
INSERT INTO `item_weapon` VALUES (21293,'bandeiras_gun_+1',26,1,0,0,0,1,1,582,65,0);
INSERT INTO `item_weapon` VALUES (21294,'hgafircian',26,1,54,0,0,1,1,660,70,0);
INSERT INTO `item_weapon` VALUES (21295,'beryllium_arrow',25,0,0,0,0,1,1,90,77,0);
INSERT INTO `item_weapon` VALUES (21296,'chrono_bullet',26,1,0,0,0,1,1,240,300,0);
INSERT INTO `item_weapon` VALUES (21297,'chrono_arrow',25,0,0,0,0,1,1,90,110,0);
INSERT INTO `item_weapon` VALUES (21298,'artemiss_arrow',25,0,0,0,0,1,1,90,101,0);
INSERT INTO `item_weapon` VALUES (21299,'yoichis_arrow',25,0,0,0,0,1,1,90,89,0);
INSERT INTO `item_weapon` VALUES (21300,'divine_arrow',25,0,0,0,0,1,1,90,85,0);
INSERT INTO `item_weapon` VALUES (21301,'porxie_arrow',25,0,0,0,0,1,1,90,80,0);
INSERT INTO `item_weapon` VALUES (21302,'eminent_arrow',25,0,0,0,0,1,1,90,79,0);
INSERT INTO `item_weapon` VALUES (21303,'rakaznar_arrow',25,0,0,0,0,1,1,90,78,0);
INSERT INTO `item_weapon` VALUES (21304,'raaz_arrow',25,0,0,0,0,1,1,90,74,0);
INSERT INTO `item_weapon` VALUES (21305,'tulfaire_arrow',25,0,0,0,0,1,1,90,65,0);
INSERT INTO `item_weapon` VALUES (21306,'adlivun_arrow',25,0,0,0,0,1,1,90,74,0);
INSERT INTO `item_weapon` VALUES (21307,'achiyal._arrow',25,0,0,0,0,1,1,90,87,0);
INSERT INTO `item_weapon` VALUES (21308,'mantid_arrow',25,0,0,0,0,1,1,90,63,0);
INSERT INTO `item_weapon` VALUES (21309,'chapuli_arrow',25,0,0,0,0,1,1,90,48,0);
INSERT INTO `item_weapon` VALUES (21310,'raetic_arrow',25,0,0,0,0,1,1,90,80,0);
INSERT INTO `item_weapon` VALUES (21311,'quelling_bolt',26,0,0,0,0,1,1,192,145,0);
INSERT INTO `item_weapon` VALUES (21312,'divine_bolt',26,0,0,0,0,1,1,192,120,0);
INSERT INTO `item_weapon` VALUES (21313,'gashing_bolt',26,0,0,0,0,1,1,192,100,0);
INSERT INTO `item_weapon` VALUES (21314,'abrasion_bolt',26,0,0,0,0,1,1,192,110,0);
INSERT INTO `item_weapon` VALUES (21315,'righteous_bolt',26,0,0,0,0,1,1,192,55,0);
INSERT INTO `item_weapon` VALUES (21316,'eminent_bolt',26,0,0,0,0,1,1,192,113,0);
INSERT INTO `item_weapon` VALUES (21317,'rakaznar_bolt',26,0,0,0,0,1,1,192,112,0);
INSERT INTO `item_weapon` VALUES (21318,'bismuth_bolt',26,0,0,0,0,1,1,192,105,0);
INSERT INTO `item_weapon` VALUES (21319,'titanium_bolt',26,0,0,0,1,1,1,192,96,0);
INSERT INTO `item_weapon` VALUES (21320,'adlivun_bolt',26,0,0,0,0,1,1,192,105,0);
INSERT INTO `item_weapon` VALUES (21321,'achiyal._bolt',26,0,0,0,0,1,1,192,124,0);
INSERT INTO `item_weapon` VALUES (21322,'damascus_bolt',26,0,0,0,0,1,1,192,94,0);
INSERT INTO `item_weapon` VALUES (21323,'oxidant_bolt',26,0,0,0,0,1,1,192,45,0);
INSERT INTO `item_weapon` VALUES (21324,'midrium_bolt',26,0,0,0,0,1,1,192,75,0);
INSERT INTO `item_weapon` VALUES (21325,'devastating_bullet',26,1,0,0,0,1,1,240,277,0);
INSERT INTO `item_weapon` VALUES (21326,'living_bullet',26,1,0,0,0,1,1,240,245,0);
INSERT INTO `item_weapon` VALUES (21327,'eradicating_bullet',26,1,0,0,0,1,1,240,289,0);
INSERT INTO `item_weapon` VALUES (21328,'divine_bullet',26,1,0,0,0,1,1,240,250,0);
INSERT INTO `item_weapon` VALUES (21329,'stinger_bullet',26,1,0,0,0,1,1,249,254,0);
INSERT INTO `item_weapon` VALUES (21330,'decimating_bullet',26,1,0,0,0,1,1,240,220,0);
INSERT INTO `item_weapon` VALUES (21331,'eminent_bullet',26,1,0,0,0,1,1,240,238,0);
INSERT INTO `item_weapon` VALUES (21332,'rakaznar_bullet',26,1,0,0,0,1,1,240,237,0);
INSERT INTO `item_weapon` VALUES (21333,'bismuth_bullet',26,1,0,0,0,1,1,240,214,0);
INSERT INTO `item_weapon` VALUES (21334,'animikii_bullet',26,1,0,0,0,1,1,240,240,0);
INSERT INTO `item_weapon` VALUES (21335,'titanium_bullet',26,1,0,0,0,1,1,240,175,0);
INSERT INTO `item_weapon` VALUES (21336,'adlivun_bullet',26,1,0,0,0,1,1,240,214,0);
INSERT INTO `item_weapon` VALUES (21337,'achiyal._bullet',26,1,0,0,0,1,1,240,253,0);
INSERT INTO `item_weapon` VALUES (21338,'damascus_bullet',26,1,0,0,0,1,1,240,145,0);
INSERT INTO `item_weapon` VALUES (21339,'midrium_bullet',26,1,0,0,0,1,1,240,115,0);
INSERT INTO `item_weapon` VALUES (21340,'halakaala',27,0,0,0,0,1,1,286,30,0);
INSERT INTO `item_weapon` VALUES (21341,'oreiads_tathlum',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21342,'erlenes_notebook',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21343,'ghastly_tathlum',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21344,'ghastly_tathlum_+1',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21345,'focal_orb',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21346,'leafkin_grenade',27,0,0,0,0,1,1,168,1,0);
INSERT INTO `item_weapon` VALUES (21347,'charitoni_sling',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21348,'narmar_boomerang',27,0,0,0,0,1,1,286,45,0);
INSERT INTO `item_weapon` VALUES (21349,'wingcutter',27,0,242,0,0,1,1,294,64,0);
INSERT INTO `item_weapon` VALUES (21350,'wingcutter_+1',27,0,242,0,0,1,1,286,65,0);
INSERT INTO `item_weapon` VALUES (21351,'roppo_shuriken',27,3,81,0,0,1,1,192,71,0);
INSERT INTO `item_weapon` VALUES (21352,'roppo_shuriken_+1',27,3,94,0,0,1,1,188,72,0);
INSERT INTO `item_weapon` VALUES (21353,'happo_shuriken',27,3,215,0,0,1,1,192,98,0);
INSERT INTO `item_weapon` VALUES (21354,'happo_shuriken_+1',27,3,228,0,0,1,1,188,99,0);
INSERT INTO `item_weapon` VALUES (21355,'hachiya_shuriken',27,3,215,0,0,1,1,192,90,0);
INSERT INTO `item_weapon` VALUES (21356,'suppa_shuriken',27,3,215,0,0,1,1,192,92,0);
INSERT INTO `item_weapon` VALUES (21357,'togakushi_shuriken',27,3,242,0,0,1,1,192,104,0);
INSERT INTO `item_weapon` VALUES (21358,'plumose_sachet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21359,'quartz_tathlum_+1',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21360,'leisure_musk_+1',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21361,'esper_stone_+1',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21362,'ombre_tathlum_+1',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21363,'hasty_pinion_+1',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21364,'elders_grip_+1',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (21365,'dilettantes_grip_+1',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (21366,'floestone',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21367,'tengu-no-hane',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21368,'bestas_bane',27,0,242,0,0,1,1,286,65,0);
INSERT INTO `item_weapon` VALUES (21369,'moggie_goodie_bag',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21370,'gobbie_goodie_bag',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21371,'ginsen',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21372,'dunna',45,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21373,'sihirik',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21374,'paeapua',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21375,'magneto',0,10,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21376,'inlamvuyeso',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21377,'idaraaja',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21378,'yetshila',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21379,'yetshila_+1',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21380,'vanir_battery',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21381,'seraphicaller',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21382,'dosis_tathlum',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21383,'eminent_sachet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21384,'kalboron_stone',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21385,'aqreqaq_bomblet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21386,'jukukik_feather',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21387,'convocaller',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21388,'dashavatara_sachet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21389,'honed_tathlum',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21390,'albin_bane',27,0,242,0,0,1,1,240,66,0);
INSERT INTO `item_weapon` VALUES (21391,'seki_shuriken',27,3,242,0,0,1,1,192,101,0);
INSERT INTO `item_weapon` VALUES (21392,'animator_z',0,10,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21393,'arasy_sachet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21394,'sancus_sachet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21395,'sancus_sachet_+1',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21396,'regal_gem',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21398,'marsyas',42,0,0,0,0,0,1,240,3,0);
INSERT INTO `item_weapon` VALUES (21399,'nibiru_harp',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (21400,'blurred_harp',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (21401,'blurred_harp_+1',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (21402,'damani_horn',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (21403,'damani_horn_+1',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (21404,'linos',42,0,0,0,0,0,1,240,3,0);
INSERT INTO `item_weapon` VALUES (21405,'eminent_flute',42,0,0,0,0,0,1,240,3,0);
INSERT INTO `item_weapon` VALUES (21406,'homestead_flute',42,0,0,0,0,0,1,240,3,0);
INSERT INTO `item_weapon` VALUES (21407,'terpander',41,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21408,'cama._harp',41,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (21409,'forefront_flute',42,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21410,'giuoco_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (21411,'balarama_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (21412,'capitoline_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (21413,'clemency_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (21414,'willpower_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (21415,'forefathers_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (21416,'refined_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (21417,'refined_grip_+1',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (21418,'rigorous_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (21419,'rigorous_grip_+1',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (21420,'benthos_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (21421,'immolation_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (21422,'kupayopl',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (21423,'tardus_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (21424,'zuuxowu_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (21425,'lentus_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (21426,'achaq_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (21427,'bloodrain_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (21428,'tzacab_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (21429,'mephitis_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (21430,'hesperiidae',0,0,0,0,0,0,1,999,1,0);   -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21431,'coiste_bodhar',0,0,0,0,0,0,1,999,1,0); -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21432,'epitaph',0,0,0,0,0,0,1,999,1,0);       -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21433,'neo_animator',0,10,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21438,'poisonous_broth',0,100,0,0,0,0,1,0,8776,0);
INSERT INTO `item_weapon` VALUES (21439,'venomous_broth',0,101,0,0,0,0,1,0,8777,0);
INSERT INTO `item_weapon` VALUES (21440,'sugary_broth',0,116,0,0,0,0,1,0,9034,0);
INSERT INTO `item_weapon` VALUES (21441,'glazed_broth',0,117,0,0,0,0,1,0,9035,0);
INSERT INTO `item_weapon` VALUES (21442,'sticky_webbing',0,114,0,0,0,0,1,0,9292,0);
INSERT INTO `item_weapon` VALUES (21443,'slimy_webbing',0,115,0,0,0,0,1,0,9293,0);
INSERT INTO `item_weapon` VALUES (21444,'livid_broth',0,95,0,0,0,0,1,0,1085,0);
INSERT INTO `item_weapon` VALUES (21445,'lyrical_broth',0,96,0,0,0,0,1,0,830,0);
INSERT INTO `item_weapon` VALUES (21446,'airy_broth',0,78,0,0,0,0,1,0,7231,0);
INSERT INTO `item_weapon` VALUES (21447,'crumbly_soil',0,82,0,0,0,0,1,0,2368,0);
INSERT INTO `item_weapon` VALUES (21448,'pale_sap',0,99,0,0,0,0,1,0,1857,0);
INSERT INTO `item_weapon` VALUES (21449,'dire_broth',0,85,0,0,0,0,1,0,5698,0);
INSERT INTO `item_weapon` VALUES (21450,'electrified_broth',0,86,0,0,0,0,1,0,8262,0);
INSERT INTO `item_weapon` VALUES (21451,'bug-ridden_broth',0,87,0,0,0,0,1,0,8263,0);
INSERT INTO `item_weapon` VALUES (21452,'divinator',0,10,0,0,0,0,1,0,0,0);
INSERT INTO `item_weapon` VALUES (21453,'em._animator',0,10,0,0,0,0,1,0,0,0);
INSERT INTO `item_weapon` VALUES (21454,'f._animator',0,10,0,0,0,0,1,759,0,0);
INSERT INTO `item_weapon` VALUES (21455,'alternator',0,10,0,0,0,0,1,0,0,0);
INSERT INTO `item_weapon` VALUES (21456,'animator_p',0,10,0,0,0,0,1,0,0,0);
INSERT INTO `item_weapon` VALUES (21457,'animator_p_+1',0,10,0,0,0,0,1,0,0,0);
INSERT INTO `item_weapon` VALUES (21458,'animator_p_ii',0,11,0,0,0,0,1,0,0,0);
INSERT INTO `item_weapon` VALUES (21459,'animator_p_ii_+1',0,11,0,0,0,0,1,0,0,0);
INSERT INTO `item_weapon` VALUES (21460,'matre_bell',45,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21461,'filiae_bell',45,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21462,'eminent_bell',45,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21463,'nepote_bell',45,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (21464,'rancid_broth',0,106,0,0,0,0,1,0,0,0);
INSERT INTO `item_weapon` VALUES (21465,'pungent_broth',0,107,0,0,0,0,1,0,0,0);
INSERT INTO `item_weapon` VALUES (21466,'frizzante_broth',0,88,0,0,0,0,1,0,0,0);
INSERT INTO `item_weapon` VALUES (21467,'spumante_broth',0,89,0,0,0,0,1,0,0,0);
INSERT INTO `item_weapon` VALUES (21468,'zestful_sap',0,126,0,0,0,0,1,0,0,0);
INSERT INTO `item_weapon` VALUES (21469,'gassy_sap',0,127,0,0,0,0,1,0,0,0);
INSERT INTO `item_weapon` VALUES (21470,'decaying_broth',0,83,0,0,0,0,1,0,0,0);
INSERT INTO `item_weapon` VALUES (21471,'putrescent_broth',0,84,0,0,0,0,1,0,0,0);
INSERT INTO `item_weapon` VALUES (21472,'turpid_broth',0,121,0,0,0,0,1,0,0,0);
INSERT INTO `item_weapon` VALUES (21473,'feculent_broth',0,122,0,0,0,0,1,0,0,0);
INSERT INTO `item_weapon` VALUES (21476,'doomsday',26,1,242,0,0,1,1,680,120,0);
INSERT INTO `item_weapon` VALUES (21477,'atalanta',26,0,228,0,0,1,1,130,69,0);
INSERT INTO `item_weapon` VALUES (21478,'moros_cross._+1',26,0,228,0,0,1,1,432,131,0);
INSERT INTO `item_weapon` VALUES (21479,'tsoa._crossbow',26,0,242,0,0,1,1,288,104,0);
INSERT INTO `item_weapon` VALUES (21480,'blurred_crossbow',26,0,242,0,0,1,1,288,120,0);
INSERT INTO `item_weapon` VALUES (21481,'blurred_cross._+1',26,0,242,0,0,1,1,280,121,0);
INSERT INTO `item_weapon` VALUES (21482,'compensator',26,1,242,0,0,1,1,480,89,0);
INSERT INTO `item_weapon` VALUES (21483,'malison',26,1,242,0,0,1,1,480,92,0);
INSERT INTO `item_weapon` VALUES (21484,'malison_+1',26,1,242,0,0,1,1,466,93,0);
INSERT INTO `item_weapon` VALUES (21485,'fomalhaut',26,1,269,0,0,1,1,600,167,0);
INSERT INTO `item_weapon` VALUES (21488,'jug_of_pristine_sap',0,102,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (21489,'jug_of_truly_pristine_sap',0,103,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (21490,'aged_humus',0,77,0,0,0,1,1,2295,257,0);
INSERT INTO `item_weapon` VALUES (21492,'insipid_broth',0,93,0,0,0,0,1,2211,6734,0);
INSERT INTO `item_weapon` VALUES (21493,'deepwater_broth',0,94,0,0,0,0,1,2212,6735,0);
INSERT INTO `item_weapon` VALUES (21494,'wetlands_broth',0,123,0,0,0,0,1,2213,9552,0);
INSERT INTO `item_weapon` VALUES (21495,'heavenly_broth',0,124,0,0,0,0,1,2214,9553,0);
INSERT INTO `item_weapon` VALUES (21496,'furious_broth',0,92,0,0,0,0,1,2215,3154,0);
INSERT INTO `item_weapon` VALUES (21497,'rapid_broth',0,104,0,0,0,0,1,2216,5203,0);
INSERT INTO `item_weapon` VALUES (21498,'crackling_broth',0,80,0,0,0,0,1,2217,3412,0);
INSERT INTO `item_weapon` VALUES (21499,'creepy_broth',0,81,0,0,0,0,1,2218,3669,0);
INSERT INTO `item_weapon` VALUES (21504,'arasy_sainti',1,0,242,242,188,4,1,561,107,0);
INSERT INTO `item_weapon` VALUES (21505,'arasy_sainti_+1',1,0,242,242,188,4,1,559,108,0);
INSERT INTO `item_weapon` VALUES (21506,'jolt_counter',1,0,242,242,188,4,1,606,180,0);    -- DMG:+180 Delay:+126
INSERT INTO `item_weapon` VALUES (21507,'jolt_counter_+1',1,0,242,242,188,4,1,601,181,0); -- DMG:+181 Delay:+121
INSERT INTO `item_weapon` VALUES (21509,'premium_mogti',1,0,0,0,0,4,1,576,1,0);           -- DMG:+1 Delay:+96
INSERT INTO `item_weapon` VALUES (21510,'voluspa_knuckles',1,0,215,215,215,4,1,576,121,0);
INSERT INTO `item_weapon` VALUES (21511,'hep._baghnakhs',1,0,242,242,188,4,1,570,158,0);  -- DMG:+158 Delay:+90
INSERT INTO `item_weapon` VALUES (21512,'hep._baghnakhs_+1',1,0,242,242,188,4,1,561,159,0); -- DMG:+159 Delay:+81
INSERT INTO `item_weapon` VALUES (21513,'raetic_baghnakhs',1,0,242,242,215,4,1,570,160,0); -- DMG:+160 Delay:90
INSERT INTO `item_weapon` VALUES (21514,'rae._baghnakhs_+1',1,0,242,242,215,4,1,561,161,0); -- DMG:+161 Delay:+81
INSERT INTO `item_weapon` VALUES (21515,'tokko_knuckles',1,0,215,215,215,4,1,576,121,0);  -- DMG:+121 Delay:+96
INSERT INTO `item_weapon` VALUES (21516,'ajja_knuckles',1,0,223,223,223,4,1,576,136,0);   -- DMG:+136 Delay:+96
INSERT INTO `item_weapon` VALUES (21517,'eletta_knuckles',1,0,231,231,231,4,1,576,151,0); -- DMG:+151 Delay:+96
INSERT INTO `item_weapon` VALUES (21518,'kaja_knuckles',1,0,242,242,242,4,1,576,165,0);   -- DMG:+165 Delay:+96
INSERT INTO `item_weapon` VALUES (21519,'karambit',1,0,250,250,250,4,1,576,180,0);        -- DMG:+180 Delay:+96
INSERT INTO `item_weapon` VALUES (21520,'ethereal_fists',1,0,0,0,0,4,3,576,-2,0);          -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21521,'melee_fists',1,0,242,242,228,4,1,606,190,0);     -- DMG:+190 Delay:+126
INSERT INTO `item_weapon` VALUES (21522,'hes._fists',1,0,255,255,242,4,1,601,191,0);      -- DMG:+191 Delay:+121
INSERT INTO `item_weapon` VALUES (21523,'sagitta',1,0,269,269,255,4,1,601,192,0);         -- DMG:+192 Delay:+121
INSERT INTO `item_weapon` VALUES (21524,'pantin_fists',1,0,242,242,228,4,1,606,190,0);    -- DMG:+190 Delay:+126
INSERT INTO `item_weapon` VALUES (21525,'pitre_fists',1,0,255,255,242,4,1,601,191,0);     -- DMG:+191 Delay:+121
INSERT INTO `item_weapon` VALUES (21526,'xiucoatl',1,0,269,269,255,4,1,601,192,0);        -- DMG:+192 Delay:+121
INSERT INTO `item_weapon` VALUES (21527,'sakpatas_fists',1,0,255,255,242,4,1,576,165,0); -- DMG:+165 Delay:+96
INSERT INTO `item_weapon` VALUES (21528,'dragon_fangs',1,0,269,269,269,4,1,606,188,0);
INSERT INTO `item_weapon` VALUES (21529,'premium_heart',1,0,269,269,269,4,1,576,172,0); -- DMG:+172 Delay:+96
INSERT INTO `item_weapon` VALUES (21530,'tokkosho',1,0,0,0,0,4,1,576,1,0); -- DMG:+1 Delay:+96
INSERT INTO `item_weapon` VALUES (21531,'prime_fists',1,0,252,252,252,4,1,596,181,0); -- DMG:+181 Delay:+116
INSERT INTO `item_weapon` VALUES (21532,'varga_purnikawa',1,0,252,252,252,4,1,596,181,0); -- DMG:+181 Delay:+116
INSERT INTO `item_weapon` VALUES (21533,'varga_purnikawa',1,0,260,260,260,4,1,596,192,0); -- DMG:+192 Delay:+116
INSERT INTO `item_weapon` VALUES (21534,'varga_purnikawa',1,0,269,269,269,4,1,596,202,0); -- DMG:+202 Delay:+116
INSERT INTO `item_weapon` VALUES (21535,'varga_purnikawa',1,0,277,277,277,4,1,596,213,0); -- DMG:+213 Delay:+116
INSERT INTO `item_weapon` VALUES (21536,'dazbogs_knuckles',1,0,0,0,0,4,3,576,1,0);        -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21537,'lizard_fangs',1,0,0,0,0,4,3,606,1,0);           -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21538,'lizard_fangs_+1',1,0,0,0,0,4,3,601,2,0);       -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21539,'dathaba_claws',1,0,0,0,0,4,3,546,129,0);       -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21540,'dragon_fangs',1,0,0,0,0,4,3,606,217,0);    -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21541,'premium_hearts',1,0,0,0,0,4,3,576,195,0);    -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21542,'ja_ja_mace',11,0,0,0,0,3,1,340,1,0);         -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21543,'ryofu_uchiwa',11,0,0,0,0,3,1,216,1,0);       -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21544,'skia_knuckles',1,0,0,0,0,4,1,1239,1,0);         -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21545,'arctus_knuckles',1,0,0,0,0,4,1,1239,1,0);       -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21546,'telognophos_knuckles',1,0,0,0,0,4,1,1239,1,0);  -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21547,'auge_knuckles',1,0,0,0,0,4,1,576,171,0);        -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21548,'daduchos_knuckles',1,0,0,0,0,4,1,571,172,0);    -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21549,'telopanos_knuckles',1,0,0,0,0,4,1,571,173,0);   -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21554,'arasy_knife',2,0,242,242,188,1,1,183,94,0);
INSERT INTO `item_weapon` VALUES (21555,'arasy_knife_+1',2,0,242,242,188,1,1,178,95,0);
INSERT INTO `item_weapon` VALUES (21556,'beryllium_kris',2,0,228,228,188,1,1,192,125,0);  -- DMG:125 Delay:192
INSERT INTO `item_weapon` VALUES (21557,'beryllium_kris_+1',2,0,228,228,188,1,1,187,126,0); -- DMG:126 Delay:187
INSERT INTO `item_weapon` VALUES (21558,'rune_kris',2,0,0,0,0,1,1,192,24,0);              -- DMG:24 Delay:192
INSERT INTO `item_weapon` VALUES (21559,'raetic_kris',2,0,242,242,215,1,1,192,128,0);     -- DMG:128 Delay:192
INSERT INTO `item_weapon` VALUES (21560,'raetic_kris_+1',2,0,242,242,215,1,1,187,129,0);  -- DMG:129 Delay:187
INSERT INTO `item_weapon` VALUES (21561,'tokko_knife',2,0,215,215,215,1,1,180,97,0);      -- DMG:97 Delay:180
INSERT INTO `item_weapon` VALUES (21562,'ajja_knife',2,0,223,223,223,1,1,180,105,0);      -- DMG:105 Delay:180
INSERT INTO `item_weapon` VALUES (21563,'eletta_knife',2,0,231,231,231,1,1,180,110,0);    -- DMG:110 Delay:180
INSERT INTO `item_weapon` VALUES (21564,'kaja_knife',2,0,242,242,242,1,1,180,117,0);      -- DMG:117 Delay:180
INSERT INTO `item_weapon` VALUES (21565,'tauret',2,0,250,250,250,1,1,180,125,0);          -- DMG:125 Delay:180
INSERT INTO `item_weapon` VALUES (21566,'voluspa_knife',2,0,215,215,215,1,1,195,104,0);
INSERT INTO `item_weapon` VALUES (21567,'gletis_knife',2,0,255,255,242,1,1,200,133,0);  -- DMG:133 Delay:200
INSERT INTO `item_weapon` VALUES (21568,'acrontica',2,0,0,0,0,1,1,201,138,0);             -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21569,'chocobo_knife',2,0,269,269,269,1,1,176,121,0); -- DMG:121 Delay:176
INSERT INTO `item_weapon` VALUES (21570,'air_knife',2,0,269,269,269,1,1,150,103,0);
INSERT INTO `item_weapon` VALUES (21571,'ethereal_dagger',2,0,0,0,0,1,1,180,1,0);         -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21572,'esoteric_athame',2,0,0,0,0,1,1,180,1,0);         -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21573,'assassins_knife',2,0,242,242,228,1,1,196,130,0); -- DMG:130 Delay:196
INSERT INTO `item_weapon` VALUES (21574,'plun._knife',2,0,255,255,242,1,1,189,131,0);     -- DMG:131 Delay:189
INSERT INTO `item_weapon` VALUES (21575,'gandring',2,0,269,269,255,1,1,189,132,0);        -- DMG:132 Delay:189
INSERT INTO `item_weapon` VALUES (21576,'bards_knife',2,0,242,242,228,1,1,196,130,0);     -- DMG:130 Delay:196
INSERT INTO `item_weapon` VALUES (21577,'bihu_knife',2,0,255,255,242,1,1,189,131,0);      -- DMG:131 Delay:189
INSERT INTO `item_weapon` VALUES (21578,'barfawc',2,0,269,269,255,1,1,189,132,0);         -- DMG:132 Delay:189
INSERT INTO `item_weapon` VALUES (21579,'comm._knife',2,0,242,242,228,1,1,196,130,0);     -- DMG:130 Delay:196
INSERT INTO `item_weapon` VALUES (21580,'lanun_knife',2,0,255,255,242,1,1,189,131,0);     -- DMG:131 Delay:189
INSERT INTO `item_weapon` VALUES (21581,'rostam',2,0,269,269,255,1,1,189,132,0);          -- DMG:132 Delay:189
INSERT INTO `item_weapon` VALUES (21582,'etoile_knife',2,0,242,242,228,1,1,196,130,0);    -- DMG:130 Delay:196
INSERT INTO `item_weapon` VALUES (21583,'horos_knife',2,0,255,255,242,1,1,189,131,0);     -- DMG:131 Delay:189
INSERT INTO `item_weapon` VALUES (21584,'setan_kober',2,0,269,269,255,1,1,189,132,0);     -- DMG:132 Delay:189
INSERT INTO `item_weapon` VALUES (21585,'crepuscular_knife',2,0,248,248,248,1,1,190,133,0);
INSERT INTO `item_weapon` VALUES (21586,'prime_dagger',2,0,252,252,252,1,1,176,117,0); -- DMG:117 Delay:176
INSERT INTO `item_weapon` VALUES (21587,'mpu_gandring',2,0,252,252,252,1,1,176,117,0); -- DMG:117 Delay:176
INSERT INTO `item_weapon` VALUES (21588,'mpu_gandring',2,0,260,260,260,1,1,176,124,0); -- DMG:124 Delay:176
INSERT INTO `item_weapon` VALUES (21589,'mpu_gandring',2,0,269,269,269,1,1,176,130,0); -- DMG:130 Delay:176
INSERT INTO `item_weapon` VALUES (21590,'mpu_gandring',2,0,269,269,269,1,1,176,137,0); -- DMG:137 Delay:176
INSERT INTO `item_weapon` VALUES (21591,'dathaba_knife',2,0,0,0,0,1,1,195,130,0);         -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21592,'chocobo_knife',2,0,0,0,0,1,1,176,134,0);         -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21593,'air_knife',2,0,0,0,0,1,1,150,114,0);             -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21594,'skia_knife',2,0,0,0,0,1,1,999,1,0);              -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21595,'arctus_knife',2,0,0,0,0,1,1,999,1,0);            -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21596,'telognophos_knife',2,0,0,0,0,1,1,999,1,0);       -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21597,'auge_knife',2,0,0,0,0,1,1,195,126,0);            -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21598,'daduchos_knife',2,0,0,0,0,1,1,189,127,0);        -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21599,'telopanos_knife',2,0,0,0,0,1,1,189,128,0);       -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21600,'prophetic_knife',2,0,0,0,0,1,1,181,125,0);       -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21602,'onion_sword_iii',3,0,0,0,0,2,1,240,183,0);       -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21603,'save_the_queen_iii',3,0,0,0,0,2,1,264,201,0); -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21604,'arasy_sword',3,0,242,242,188,2,1,240,123,0);
INSERT INTO `item_weapon` VALUES (21605,'arasy_sword_+1',3,0,242,242,188,2,1,236,124,0);
INSERT INTO `item_weapon` VALUES (21606,'enriching_sword',3,0,242,242,188,2,1,240,156,0);
INSERT INTO `item_weapon` VALUES (21607,'enr._sword_+1',3,0,242,242,188,2,1,233,157,0);
INSERT INTO `item_weapon` VALUES (21608,'onion_sword_ii',3,0,0,0,0,2,1,240,1,0);          -- DMG:1 Delay:240
INSERT INTO `item_weapon` VALUES (21609,'save_the_queen_ii',3,0,0,0,0,2,1,264,1,0);       -- DMG:1 Delay:264
INSERT INTO `item_weapon` VALUES (21610,'hepatizon_rapier',3,0,242,242,201,1,1,224,146,0); -- DMG:146 Delay:224
INSERT INTO `item_weapon` VALUES (21611,'hep._rapier_+1',3,0,242,242,201,1,1,218,147,0);  -- DMG:147 Delay:218
INSERT INTO `item_weapon` VALUES (21612,'raetic_blade',3,0,242,242,215,2,1,236,157,0);    -- DMG:157 Delay:236
INSERT INTO `item_weapon` VALUES (21613,'raetic_blade_+1',3,0,242,242,215,2,1,230,158,0); -- DMG:158 Delay:230
INSERT INTO `item_weapon` VALUES (21614,'hepatizon_sapara',3,0,242,242,188,2,1,236,154,0); -- DMG:154 Delay:236
INSERT INTO `item_weapon` VALUES (21615,'hep._sapara_+1',3,0,242,242,188,2,1,230,155,0);  -- DMG:155 Delay:230
INSERT INTO `item_weapon` VALUES (21617,'tokko_sword',3,0,215,215,215,2,1,240,130,0);     -- DMG:130 Delay:240
INSERT INTO `item_weapon` VALUES (21618,'ajja_sword',3,0,223,223,223,2,1,240,140,0);      -- DMG:140 Delay:240
INSERT INTO `item_weapon` VALUES (21619,'eletta_sword',3,0,231,231,231,2,1,240,146,0);    -- DMG:146 Delay:240
INSERT INTO `item_weapon` VALUES (21620,'kaja_sword',3,0,242,242,242,2,1,240,156,0);      -- DMG:156 Delay:240
INSERT INTO `item_weapon` VALUES (21621,'naegling',3,0,250,250,250,2,1,240,166,0);        -- DMG:166 Delay:240
INSERT INTO `item_weapon` VALUES (21622,'voluspa_sword',3,0,215,215,215,2,1,233,126,0);
INSERT INTO `item_weapon` VALUES (21623,'twinned_blade',3,0,0,0,0,2,1,240,1,0);
INSERT INTO `item_weapon` VALUES (21624,'ethereal_sword',3,0,0,0,0,2,1,240,1,0);          -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21625,'duelists_sword',3,0,242,242,228,2,1,268,178,0);  -- DMG:178 Delay:268
INSERT INTO `item_weapon` VALUES (21626,'vitiation_sword',3,0,255,255,242,2,1,260,179,0); -- DMG:179 Delay:260
INSERT INTO `item_weapon` VALUES (21627,'crocea_mors',3,0,269,269,255,2,1,260,180,0);     -- DMG:180 Delay:260
INSERT INTO `item_weapon` VALUES (21628,'valor_sword',3,0,242,242,228,2,1,268,178,0);     -- DMG:178 Delay:268
INSERT INTO `item_weapon` VALUES (21629,'cabal._sword',3,0,255,255,242,2,1,260,179,0);    -- DMG:179 Delay:260
INSERT INTO `item_weapon` VALUES (21630,'moralltach',3,0,269,269,255,2,1,260,180,0);      -- DMG:180 Delay:260
INSERT INTO `item_weapon` VALUES (21631,'mirage_sword',3,0,242,242,228,2,1,268,178,0);    -- DMG:178 Delay:268
INSERT INTO `item_weapon` VALUES (21632,'luhlaza_sword',3,0,255,255,242,2,1,260,179,0);   -- DMG:179 Delay:260
INSERT INTO `item_weapon` VALUES (21633,'zomorrodnegar',3,0,269,269,255,2,1,260,180,0);   -- DMG:180 Delay:260
INSERT INTO `item_weapon` VALUES (21635,'malignance_sword',3,0,242,242,228,2,1,264,183,0);
INSERT INTO `item_weapon` VALUES (21636,'nihility',3,0,0,0,0,2,1,240,1,0);                -- DMG:1 Delay:240
INSERT INTO `item_weapon` VALUES (21637,'sakpatas_sword',3,0,248,248,248,2,1,240,160,0); -- DMG:160 Delay:240
INSERT INTO `item_weapon` VALUES (21638,'extinction',3,0,0,0,0,2,1,240,1,0); -- DMG:1 Delay:240
INSERT INTO `item_weapon` VALUES (21640,'onion_sword_iii',3,0,269,269,269,2,1,240,165,0);
INSERT INTO `item_weapon` VALUES (21641,'save_the_queen_iii',3,0,0,0,0,2,1,264,182,0); -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21642,'prime_sword',3,0,0,0,0,2,1,233,156,0);        -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21643,'caliburnus',3,0,0,0,0,2,1,233,156,0);         -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21644,'caliburnus',3,0,0,0,0,2,1,233,165,0);         -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21645,'caliburnus',3,0,0,0,0,2,1,233,172,0);         -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21646,'caliburnus',3,0,0,0,0,2,1,233,181,0);         -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21647,'dathaba_hanger',3,0,0,0,0,2,1,225,150,0);        -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21648,'dathaba_sword',4,0,0,0,0,2,1,456,304,0);        -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21649,'helheim',4,0,0,0,0,2,1,431,336,0);            -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21650,'prime_blade',4,0,0,0,0,2,1,431,288,0);        -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21651,'helheim',4,0,0,0,0,2,1,431,288,0);            -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21652,'helheim',4,0,0,0,0,2,1,431,306,0);            -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21653,'helheim',4,0,0,0,0,2,1,431,318,0);            -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21654,'arasy_claymore',4,0,242,242,188,2,1,489,251,0);
INSERT INTO `item_weapon` VALUES (21655,'arasy_claymore_+1',4,0,242,242,188,2,1,475,252,0);
INSERT INTO `item_weapon` VALUES (21656,'dyrnwyn',4,0,228,228,228,2,1,480,313,0);
INSERT INTO `item_weapon` VALUES (21657,'dyrnwyn_+1',4,0,228,228,228,2,1,466,314,0);
INSERT INTO `item_weapon` VALUES (21658,'brave_blade_ii',4,0,0,0,0,2,1,480,1,0);          -- DMG:1 Delay:480
INSERT INTO `item_weapon` VALUES (21659,'beryllium_sword',4,0,242,242,188,2,1,444,289,0); -- DMG:289 Delay:444
INSERT INTO `item_weapon` VALUES (21660,'bery._sword_+1',4,0,242,242,118,2,1,431,290,0);  -- DMG:290 Delay:431
INSERT INTO `item_weapon` VALUES (21661,'rune_algol',4,0,0,0,0,2,1,489,80,0);             -- DMG:80 Delay:489
INSERT INTO `item_weapon` VALUES (21662,'raetic_algol',4,0,242,242,215,2,1,489,326,0);    -- DMG:326 Delay:489
INSERT INTO `item_weapon` VALUES (21663,'raetic_algol_+1',4,0,242,242,215,2,1,474,327,0); -- DMG:327 Delay:474
INSERT INTO `item_weapon` VALUES (21664,'zantetsuken_x',4,0,0,0,0,2,1,456,323,0);           -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21665,'voluspa_blade',4,0,215,215,215,2,1,480,260,0);
INSERT INTO `item_weapon` VALUES (21666,'ethereal_great_sword',4,0,0,0,0,2,1,480,1,0);    -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21667,'futhark_claymore',4,0,242,242,228,2,1,494,330,0); -- DMG:330 Delay:494
INSERT INTO `item_weapon` VALUES (21668,'peord_claymore',4,0,255,255,242,2,1,480,331,0);   -- DMG:331 Delay:480
INSERT INTO `item_weapon` VALUES (21669,'morgelai',4,0,269,269,255,2,1,480,332,0);         -- DMG:332 Delay:480
INSERT INTO `item_weapon` VALUES (21670,'tokko_claymore',4,0,215,215,215,2,1,480,260,0);   -- DMG:260 Delay:480
INSERT INTO `item_weapon` VALUES (21671,'ajja_claymore',4,0,223,223,223,2,1,480,280,0);    -- DMG:280 Delay:480
INSERT INTO `item_weapon` VALUES (21672,'eletta_claymore',4,0,231,231,231,2,1,480,293,0);  -- DMG:293 Delay:480
INSERT INTO `item_weapon` VALUES (21673,'kaja_claymore',4,0,242,242,242,2,1,480,313,0);    -- DMG:313 Delay:480
INSERT INTO `item_weapon` VALUES (21674,'nandaka',4,0,250,250,250,2,1,480,333,0);          -- DMG:333 Delay:480
INSERT INTO `item_weapon` VALUES (21675,'agwus_claymore',4,0,0,0,0,2,1,480,320,0);           -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21676,'brave_blade_iii',4,0,0,0,0,2,1,480,331,0);          -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21677,'brave_blade_iii',4,0,0,0,0,2,1,480,366,0);        -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21680,'goujian',4,0,0,0,0,2,1,480,1,0);                  -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21681,'ophidian_sword',4,0,0,0,0,2,1,480,1,0);           -- DMG:1 Delay:480
INSERT INTO `item_weapon` VALUES (21682,'lament',4,0,0,0,0,2,1,430,1,0);                   -- DMG:1 Delay:430
INSERT INTO `item_weapon` VALUES (21683,'ragnarok',4,0,269,269,242,2,1,431,304,0);
INSERT INTO `item_weapon` VALUES (21684,'caladbolg',4,0,269,269,242,2,1,430,303,0);
INSERT INTO `item_weapon` VALUES (21685,'epeolatry',4,0,269,269,242,2,1,489,305,0);
INSERT INTO `item_weapon` VALUES (21686,'zulfiqar',4,0,242,242,188,2,1,504,297,0);
INSERT INTO `item_weapon` VALUES (21687,'takoba',4,0,242,242,188,2,1,480,309,0);
INSERT INTO `item_weapon` VALUES (21688,'montante',4,0,242,242,188,2,1,489,298,0);
INSERT INTO `item_weapon` VALUES (21689,'montante_+1',4,0,242,242,188,2,1,475,299,0);
INSERT INTO `item_weapon` VALUES (21690,'ushenzi',4,0,242,242,188,2,1,444,258,0);
INSERT INTO `item_weapon` VALUES (21691,'ushenzi_+1',4,0,242,242,188,2,1,431,259,0);
INSERT INTO `item_weapon` VALUES (21693,'irradiance_blade',4,0,0,0,0,2,1,480,1,0);
INSERT INTO `item_weapon` VALUES (21694,'lionheart',4,0,269,269,188,2,1,480,336,0);
INSERT INTO `item_weapon` VALUES (21695,'nullis',4,0,242,242,188,2,1,480,279,0);
INSERT INTO `item_weapon` VALUES (21696,'nullis_+1',4,0,242,242,188,2,1,466,280,0);
INSERT INTO `item_weapon` VALUES (21697,'humility',4,0,242,242,188,2,1,480,270,0);
INSERT INTO `item_weapon` VALUES (21698,'bidenhander',4,0,242,242,188,2,1,480,261,0);
INSERT INTO `item_weapon` VALUES (21699,'nibiru_faussar',4,0,242,242,188,2,1,456,259,0);
INSERT INTO `item_weapon` VALUES (21700,'blurred_claymore',4,0,242,242,188,2,1,494,255,0);
INSERT INTO `item_weapon` VALUES (21701,'blurred_clay._+1',4,0,242,242,188,2,2,480,216,0);
INSERT INTO `item_weapon` VALUES (21702,'kladenets',4,0,242,242,188,2,1,480,260,0);
INSERT INTO `item_weapon` VALUES (21703,'kladenets_+1',4,0,242,242,188,2,1,466,261,0);
INSERT INTO `item_weapon` VALUES (21704,'arasy_tabar',5,0,242,242,188,2,1,288,148,0);
INSERT INTO `item_weapon` VALUES (21705,'arasy_tabar_+1',5,0,242,242,188,2,1,280,149,0);
INSERT INTO `item_weapon` VALUES (21706,'barbarity',5,0,242,242,188,2,1,288,188,0);
INSERT INTO `item_weapon` VALUES (21707,'barbarity_+1',5,0,242,242,188,2,1,280,189,0);
INSERT INTO `item_weapon` VALUES (21708,'beryllium_pick',5,0,242,242,188,2,1,312,203,0);  -- DMG:203 Delay:312
INSERT INTO `item_weapon` VALUES (21709,'beryllium_pick_+1',5,0,242,242,188,2,1,303,204,0); -- DMG:204 Delay:303
INSERT INTO `item_weapon` VALUES (21710,'raetic_axe',5,0,242,242,215,2,1,276,184,0);      -- DMG:184 Delay:276
INSERT INTO `item_weapon` VALUES (21711,'raetic_axe_+1',5,0,242,242,215,2,1,268,185,0);   -- DMG:185 Delay:268
INSERT INTO `item_weapon` VALUES (21712,'voluspa_axe',5,0,215,215,215,2,1,312,169,0);
INSERT INTO `item_weapon` VALUES (21713,'ethereal_axe',5,0,0,0,0,2,1,288,1,0);            -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21715,'monster_axe',5,0,242,242,228,2,1,340,229,0); -- DMG:229 Delay:340
INSERT INTO `item_weapon` VALUES (21716,'ankusa_axe',5,0,255,255,242,2,1,333,230,0);  -- DMG:230 Delay:333
INSERT INTO `item_weapon` VALUES (21717,'pangu',5,0,269,269,255,2,1,333,231,0);       -- DMG:231 Delay:333
INSERT INTO `item_weapon` VALUES (21718,'tokko_axe',5,0,215,215,215,2,1,288,156,0);   -- DMG:156 Delay:288
INSERT INTO `item_weapon` VALUES (21719,'ajja_axe',5,0,223,223,223,2,1,288,168,0);    -- DMG:168 Delay:288
INSERT INTO `item_weapon` VALUES (21720,'eletta_axe',5,0,231,231,231,2,1,288,176,0);  -- DMG:176 Delay:288
INSERT INTO `item_weapon` VALUES (21721,'kaja_axe',5,0,242,242,242,2,1,288,188,0);    -- DMG:188 Delay:288
INSERT INTO `item_weapon` VALUES (21722,'dolichenus',5,0,250,250,250,2,1,288,200,0);  -- DMG:200 Delay:288
INSERT INTO `item_weapon` VALUES (21723,'ikengas_axe',5,0,0,0,0,2,1,288,192,0);         -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21724,'agwus_axe',5,0,0,0,0,2,1,288,192,0);           -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21725,'malefic_axe',5,0,269,269,269,2,1,340,234,0);
INSERT INTO `item_weapon` VALUES (21726,'prime_pickaxe',5,0,0,0,0,2,1,280,187,0); -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21727,'spalirisos',5,0,0,0,0,2,1,280,187,0);    -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21728,'spalirisos',5,0,0,0,0,2,1,280,198,0);    -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21729,'spalirisos',5,0,0,0,0,2,1,280,207,0);    -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21730,'spalirisos',5,0,0,0,0,2,1,280,218,0);    -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21731,'dathaba_axe',5,0,0,0,0,2,1,276,184,0);       -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21732,'demonic_axe',5,0,0,0,0,2,1,340,259,0);       -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21733,'skia_axe',5,0,0,0,0,3,1,999,1,0);            -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21734,'arctus_axe',5,0,0,0,0,3,1,999,1,0);          -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21735,'telognophos_axe',5,0,0,0,0,3,1,999,1,0);     -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21736,'auge_axe',5,0,0,0,0,3,1,276,179,0);          -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21737,'daduchos_axe',5,0,0,0,0,3,1,268,180,0);      -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21738,'telopanos_axe',5,0,0,0,0,3,1,268,181,0);     -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21739,'prophetic_axe',5,0,0,0,0,3,1,288,199,0);     -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21741,'demonic_axe',5,0,0,0,0,2,1,288,1,0);   -- DMG:1 Delay:288
INSERT INTO `item_weapon` VALUES (21742,'aern_axe',5,0,0,0,0,2,1,288,1,0);      -- DMG:1 Delay:288
INSERT INTO `item_weapon` VALUES (21743,'aern_axe_ii',5,0,0,0,0,2,1,288,1,0);   -- DMG:1 Delay:288
INSERT INTO `item_weapon` VALUES (21744,'gramks_axe',5,0,0,0,0,2,1,288,1,0);    -- DMG:1 Delay:288
INSERT INTO `item_weapon` VALUES (21745,'dullahan_axe',5,0,0,0,0,2,1,288,1,0);  -- DMG:1 Delay:288
INSERT INTO `item_weapon` VALUES (21746,'digirbalag',5,0,242,242,188,2,1,276,159,0);
INSERT INTO `item_weapon` VALUES (21747,'freydis',5,0,242,242,188,2,1,276,178,0);
INSERT INTO `item_weapon` VALUES (21748,'habilitator',5,0,242,242,188,2,1,288,166,0);
INSERT INTO `item_weapon` VALUES (21749,'habilitator_+1',5,0,242,242,188,2,1,280,167,0);
INSERT INTO `item_weapon` VALUES (21750,'guttler',5,0,269,269,228,2,1,280,197,0);
INSERT INTO `item_weapon` VALUES (21751,'aymur',5,0,269,269,228,2,1,312,195,0);
INSERT INTO `item_weapon` VALUES (21752,'farsha',5,0,269,269,228,2,1,276,195,0);
INSERT INTO `item_weapon` VALUES (21753,'tri-edge',5,0,269,269,228,2,1,288,202,0);
INSERT INTO `item_weapon` VALUES (21754,'aganoshe',6,0,242,242,188,2,1,504,297,0);
INSERT INTO `item_weapon` VALUES (21755,'hodadenon',6,0,242,242,188,2,1,504,320,0);
INSERT INTO `item_weapon` VALUES (21756,'bravura',6,0,269,269,228,2,1,488,344,0);
INSERT INTO `item_weapon` VALUES (21757,'conqueror',6,0,269,269,228,2,1,504,315,0);
INSERT INTO `item_weapon` VALUES (21758,'ukonvasara',6,0,269,269,228,2,1,482,340,0);
INSERT INTO `item_weapon` VALUES (21759,'autarchs_axe',6,0,0,0,0,2,1,504,1,0);
INSERT INTO `item_weapon` VALUES (21760,'dispatchers_axe',6,0,0,0,0,2,1,480,1,0);         -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21761,'zadha_chopper',6,0,0,0,0,2,1,504,1,0);           -- DMG:1 Delay:504
INSERT INTO `item_weapon` VALUES (21762,'arasy_axe',6,0,242,242,188,2,1,504,259,0);       -- DMG:259 Delay:504
INSERT INTO `item_weapon` VALUES (21763,'arasy_axe_+1',6,0,242,242,188,2,1,489,260,0);    -- DMG:260 Delay:489
INSERT INTO `item_weapon` VALUES (21764,'drastic_axe',6,0,269,269,269,2,1,504,347,0);
INSERT INTO `item_weapon` VALUES (21765,'hepatizon_axe',6,0,242,242,188,2,1,504,329,0);   -- DMG:329 Delay:504
INSERT INTO `item_weapon` VALUES (21766,'hepatizon_axe_+1',6,0,242,242,188,2,1,489,330,0); -- DMG:330 Delay:489
INSERT INTO `item_weapon` VALUES (21767,'raetic_chopper',6,0,242,242,215,2,1,504,336,0);  -- DMG:336 Delay:504
INSERT INTO `item_weapon` VALUES (21768,'raetic_chopper_+1',6,0,242,242,215,2,1,489,337,0); -- DMG:337 Delay:489
INSERT INTO `item_weapon` VALUES (21769,'voluspa_chopper',6,0,215,215,215,2,1,504,273,0);
INSERT INTO `item_weapon` VALUES (21770,'helgoland',6,0,0,0,0,2,1,504,1,0);              -- DMG:1, Delay 504
INSERT INTO `item_weapon` VALUES (21771,'ethereal_great_axe',6,0,0,0,0,2,1,504,1,0);      -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21772,'war._chopper',6,0,242,242,228,2,1,504,336,0);   -- DMG:336 Delay:504
INSERT INTO `item_weapon` VALUES (21773,'agoge_chopper',6,0,255,255,242,2,1,489,337,0);  -- DMG:337 Delay:489
INSERT INTO `item_weapon` VALUES (21774,'labraunda',6,0,269,269,255,2,1,489,338,0);      -- DMG:338 Delay:489
INSERT INTO `item_weapon` VALUES (21775,'tokko_chopper',6,0,215,215,215,2,1,508,275,0);  -- DMG:275 Delay:508
INSERT INTO `item_weapon` VALUES (21776,'ajja_chopper',6,0,223,223,223,2,1,508,296,0);   -- DMG:296 Delay:508
INSERT INTO `item_weapon` VALUES (21777,'eletta_chopper',6,0,231,231,231,2,1,508,317,0); -- DMG:317 Delay:508
INSERT INTO `item_weapon` VALUES (21778,'kaja_chopper',6,0,242,242,242,2,1,508,338,0);   -- DMG:338 Delay:508
INSERT INTO `item_weapon` VALUES (21779,'lycurgos',6,0,250,250,250,2,1,508,359,0);       -- DMG:359 Delay:508
INSERT INTO `item_weapon` VALUES (21780,'bunzis_chopper',6,0,0,0,0,2,1,504,336,0);         -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21781,'prime_great_axe',6,0,0,0,0,2,1,488,326,0);        -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21782,'laphria',6,0,0,0,0,2,1,488,326,0);                -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21783,'laphria',6,0,0,0,0,2,1,488,346,0);                -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21784,'laphria',6,0,0,0,0,2,1,488,361,0);                -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21785,'laphria',6,0,0,0,0,2,1,488,380,0);                -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21786,'poison_axe',6,0,0,0,0,2,1,504,1,0);             -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21787,'poison_axe_+1',6,0,0,0,0,2,1,489,1,0);          -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21788,'dathaba_voulge',6,0,0,0,0,2,1,504,336,0);       -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21789,'drastic_axe',6,0,0,0,0,2,1,504,385,0);          -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21790,'skia_chopper',6,0,0,0,0,3,1,999,1,0);           -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21791,'arctus_chopper',6,0,0,0,0,3,1,999,1,0);         -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21792,'telognophos_chopper',6,0,0,0,0,3,1,999,1,0);    -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21793,'auge_chopper',6,0,0,0,0,3,1,504,328,0);         -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21794,'daduchos_chopper',6,0,0,0,0,3,1,489,329,0);     -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21795,'telopanos_chopper',6,0,0,0,0,3,1,489,330,0);    -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21804,'obschine',7,0,242,242,188,2,1,501,295,0);
INSERT INTO `item_weapon` VALUES (21805,'pixquizpan',7,0,242,242,215,2,1,501,290,0);
INSERT INTO `item_weapon` VALUES (21806,'pixquizpan_+1',7,0,242,242,215,2,1,490,291,0);
INSERT INTO `item_weapon` VALUES (21808,'apocalypse',7,0,269,269,242,2,1,513,362,0);
INSERT INTO `item_weapon` VALUES (21809,'liberator',7,0,269,269,242,2,1,528,330,0);
INSERT INTO `item_weapon` VALUES (21810,'redemption',7,0,269,269,242,2,1,502,354,0);
INSERT INTO `item_weapon` VALUES (21812,'arasy_scythe',7,0,242,242,188,2,1,528,271,0);
INSERT INTO `item_weapon` VALUES (21813,'arasy_scythe_+1',7,0,242,242,188,2,1,513,272,0);
INSERT INTO `item_weapon` VALUES (21814,'final_sickle',7,0,269,269,269,2,1,528,364,0);
INSERT INTO `item_weapon` VALUES (21815,'maliya_sickle',7,0,242,242,188,2,1,501,327,0);   -- DMG:327 Delay:501
INSERT INTO `item_weapon` VALUES (21816,'maliya_sickle_+1',7,0,242,242,188,2,1,490,328,0); -- DMG:328 Delay:490
INSERT INTO `item_weapon` VALUES (21817,'rune_scythe',7,0,0,0,0,2,1,528,90,0);            -- DMG:90 Delay:528
INSERT INTO `item_weapon` VALUES (21818,'raetic_scythe',7,0,242,242,215,2,1,528,352,0);   -- DMG:352 Delay:528
INSERT INTO `item_weapon` VALUES (21819,'raetic_scythe_+1',7,0,242,242,215,2,1,513,353,0); -- DMG:353 Delay:513
INSERT INTO `item_weapon` VALUES (21820,'lost_sickle',7,0,0,0,0,2,1,528,1,0);             -- DMG:1 Delay:528
INSERT INTO `item_weapon` VALUES (21821,'lost_sickle_+1',7,0,0,0,0,2,1,513,2,0);          -- DMG:2 Delay:513
INSERT INTO `item_weapon` VALUES (21822,'voluspa_scythe',7,0,215,215,215,2,1,528,286,0);
INSERT INTO `item_weapon` VALUES (21823,'abyss_scythe',7,0,242,242,228,2,1,528,352,0);   -- DMG:352 Delay:528
INSERT INTO `item_weapon` VALUES (21824,'fallens_scythe',7,0,255,255,242,2,1,513,353,0); -- DMG:353 Delay:513
INSERT INTO `item_weapon` VALUES (21825,'father_time',7,0,269,269,255,2,1,513,354,0);    -- DMG:354 Delay:513
INSERT INTO `item_weapon` VALUES (21826,'tokko_scythe',7,0,215,215,215,2,1,528,286,0);   -- DMG:286 Delay:528
INSERT INTO `item_weapon` VALUES (21827,'ajja_scythe',7,0,223,223,223,2,1,528,308,0);    -- DMG:308 Delay:528
INSERT INTO `item_weapon` VALUES (21828,'eletta_scythe',7,0,231,231,231,2,1,528,322,0);  -- DMG:322 Delay:528
INSERT INTO `item_weapon` VALUES (21829,'kaja_scythe',7,0,242,242,242,2,1,528,344,0);    -- DMG:344 Delay:528
INSERT INTO `item_weapon` VALUES (21830,'drepanum',7,0,250,250,250,2,1,528,366,0);       -- DMG:366 Delay:528
INSERT INTO `item_weapon` VALUES (21831,'ligeia_scythe',7,0,0,0,0,2,1,528,300,0);          -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21832,'agwus_scythe',7,0,248,248,248,2,1,528,352,0);   -- DMG:352 Delay:528
INSERT INTO `item_weapon` VALUES (21833,'prime_scythe',7,0,0,0,0,2,1,513,343,0);           -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21834,'foenaria',7,0,0,0,0,2,1,513,343,0);               -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21835,'foenaria',7,0,0,0,0,2,1,513,364,0);               -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21836,'foenaria',7,0,0,0,0,2,1,513,379,0);               -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21837,'foenaria',7,0,0,0,0,2,1,513,400,0);               -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21838,'ethereal_scythe',7,0,0,0,0,2,1,480,1,0);        -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21840,'mavens_scythe',7,0,0,0,0,2,1,480,1,0);          -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21841,'dathaba_sickle',7,0,0,0,0,2,1,501,334,0);       -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21842,'final_sickle',7,0,0,0,0,2,1,528,403,0);         -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21843,'skia_scythe',7,0,0,0,0,2,1,999,1,0);            -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21844,'arctus_scythe',7,0,0,0,0,2,1,999,1,0);          -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21845,'telognophos_scythe',7,0,0,0,0,2,1,999,1,0);     -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21846,'auge_scythe',7,0,0,0,0,2,1,528,343,0);          -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21847,'daduchos_scythe',7,0,0,0,0,2,1,513,344,0);      -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21848,'telopanos_scythe',7,0,0,0,0,2,1,513,345,0);     -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21854,'reienkyo',8,0,242,242,188,1,1,480,282,0);       -- DMG:282 Delay:480
INSERT INTO `item_weapon` VALUES (21855,'lembing',8,0,242,242,188,1,1,492,313,0);        -- DMG:313 Delay:492
INSERT INTO `item_weapon` VALUES (21856,'geirrothr',8,0,0,0,0,1,1,492,348,0);              -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21857,'gungnir',8,0,269,269,228,1,1,492,347,0);        -- DMG:347 Delay:492
INSERT INTO `item_weapon` VALUES (21858,'ryunohige',8,0,269,269,228,1,1,492,307,0);      -- DMG:307 Delay:492
INSERT INTO `item_weapon` VALUES (21859,'rhongomiant',8,0,269,269,228,1,1,492,347,0);    -- DMG:347 Delay:492
INSERT INTO `item_weapon` VALUES (21860,'aern_spear',8,0,0,0,0,1,1,396,1,0);             -- DMG:1 Delay:396
INSERT INTO `item_weapon` VALUES (21861,'aern_spear_ii',8,0,0,0,0,1,1,396,1,0);          -- DMG:1 Delay:396
INSERT INTO `item_weapon` VALUES (21862,'mizukage_naginata',8,0,0,0,0,1,1,480,1,0);      -- DMG:1 Delay:480
INSERT INTO `item_weapon` VALUES (21863,'tzee_xicus_blade',8,0,0,0,0,1,1,480,1,0);       -- DMG:1 Delay:480
INSERT INTO `item_weapon` VALUES (21864,'voluspa_lance',8,0,215,215,215,1,1,492,266,0);
INSERT INTO `item_weapon` VALUES (21865,'arasy_lance',8,0,242,242,188,1,1,492,252,0);       -- DMG:252 Delay:492
INSERT INTO `item_weapon` VALUES (21866,'arasy_lance_+1',8,0,242,242,188,1,1,478,253,0);    -- MG:253 Delay:478
INSERT INTO `item_weapon` VALUES (21867,'sha_wujings_lance',8,0,0,0,0,1,1,396,1,0);         -- DMG:1 Delay:396
INSERT INTO `item_weapon` VALUES (21868,'sha_wujings_la._+1',8,0,0,0,0,1,1,385,2,0);        -- DMG:2 Delay:385
INSERT INTO `item_weapon` VALUES (21869,'exalted_spear',8,0,228,228,188,1,1,396,258,0);     -- DMG:258 Delay:396
INSERT INTO `item_weapon` VALUES (21870,'exalted_spear_+1',8,0,228,228,188,1,1,385,259,0);  -- DMG:259 Delay:385
INSERT INTO `item_weapon` VALUES (21871,'raetic_halberd',8,0,242,242,215,1,1,396,264,0);    -- DMG:264 Delay:396
INSERT INTO `item_weapon` VALUES (21872,'raetic_halberd_+1',8,0,242,242,215,1,1,385,265,0); -- DMG:265 Delay:385
INSERT INTO `item_weapon` VALUES (21873,'ethereal_spear',8,0,0,0,0,1,1,480,1,0);         -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21874,'abyssbringer',8,0,0,0,0,1,1,396,1,0);           -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21876,'wyrm_lance',8,0,242,242,228,1,1,507,338,0);        -- DMG:338 Delay:507
INSERT INTO `item_weapon` VALUES (21877,'pteroslaver_lance',8,0,255,255,242,1,1,492,339,0); -- DMG:339 Delay:492
INSERT INTO `item_weapon` VALUES (21878,'aram',8,0,269,269,255,1,1,492,340,0);              -- DMG:340 Delay:492
INSERT INTO `item_weapon` VALUES (21879,'tokko_lance',8,0,215,215,215,1,1,480,260,0);       -- DMG:260 Delay:480
INSERT INTO `item_weapon` VALUES (21880,'ajja_lance',8,0,223,223,223,1,1,480,280,0);        -- DMG:280 Delay:480
INSERT INTO `item_weapon` VALUES (21881,'eletta_lance',8,0,231,231,231,1,1,480,293,0);      -- DMG:293 Delay:480
INSERT INTO `item_weapon` VALUES (21882,'kaja_lance',8,0,242,242,242,1,1,480,313,0);        -- DMG:313 Delay:480
INSERT INTO `item_weapon` VALUES (21883,'shining_one',8,0,250,250,250,1,1,480,333,0);       -- DMG:333 Delay:480
INSERT INTO `item_weapon` VALUES (21884,'ikengas_lance',8,0,0,0,0,1,1,492,328,0);             -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21885,'hebos_spear',8,0,0,0,0,1,1,492,339,0);               -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21886,'iapetus',8,0,0,0,0,1,1,492,1,0);
INSERT INTO `item_weapon` VALUES (21887,'prime_lance',8,0,0,0,0,1,1,492,329,0); -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21888,'gae_buide',8,0,0,0,0,1,1,492,329,0);   -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21889,'gae_buide',8,0,0,0,0,1,1,492,349,0);   -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21890,'gae_buide',8,0,0,0,0,1,1,492,364,0);   -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21891,'gae_buide',8,0,0,0,0,1,1,492,383,0);   -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21892,'dathaba_spear',8,0,0,0,0,1,1,396,264,0);           -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21893,'hebos_spear',8,0,0,0,0,1,1,492,375,0);             -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21894,'skia_halberd',8,0,0,0,0,1,1,999,1,0);              -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21895,'arctus_halberd',8,0,0,0,0,1,1,999,1,0);            -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21896,'telognophos_halberd',8,0,0,0,0,1,1,999,1,0);       -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21897,'auge_halberd',8,0,0,0,0,1,1,396,257,0);            -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21898,'daduchos_halberd',8,0,0,0,0,1,1,385,258,0);        -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21899,'telopanos_halberd',8,0,0,0,0,1,1,385,259,0);       -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21904,'kanaria',9,0,242,242,188,2,1,227,127,0);
INSERT INTO `item_weapon` VALUES (21905,'taka',9,0,228,228,215,2,1,190,123,0);
INSERT INTO `item_weapon` VALUES (21906,'kikoku',9,0,269,269,242,2,1,210,148,0);
INSERT INTO `item_weapon` VALUES (21907,'nagi',9,0,269,269,242,2,1,227,142,0);
INSERT INTO `item_weapon` VALUES (21908,'kannagi',9,0,269,269,242,2,1,210,148,0);
INSERT INTO `item_weapon` VALUES (21909,'yoshikiri',9,0,242,242,188,2,1,227,116,0);
INSERT INTO `item_weapon` VALUES (21910,'yoshikiri_+1',9,0,242,242,188,2,1,222,117,0);
INSERT INTO `item_weapon` VALUES (21911,'ethereal_katana',9,0,0,0,0,2,1,227,1,0);  -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21912,'voluspa_katana',9,0,215,215,215,2,1,227,122,0);
INSERT INTO `item_weapon` VALUES (21915,'koga_shin',9,0,242,242,228,2,1,227,152,0);     -- DMG:152 Delay:227
INSERT INTO `item_weapon` VALUES (21916,'mochi._shin.',9,0,255,255,242,2,1,222,153,0);  -- DMG:153 Delay:222
INSERT INTO `item_weapon` VALUES (21917,'fudo_masamune',9,0,269,269,255,2,1,222,154,0); -- DMG:154 Delay:222
INSERT INTO `item_weapon` VALUES (21918,'tokko_katana',9,0,215,215,215,2,1,227,122,0);  -- DMG:122 Delay:227
INSERT INTO `item_weapon` VALUES (21919,'ajja_katana',9,0,223,223,223,2,1,227,132,0);   -- DMG:132 Delay:227
INSERT INTO `item_weapon` VALUES (21920,'eletta_katana',9,0,231,231,231,2,1,227,138,0); -- DMG:138 Delay:227
INSERT INTO `item_weapon` VALUES (21921,'kaja_katana',9,0,242,242,242,2,1,227,148,0);   -- DMG:148 Delay:227
INSERT INTO `item_weapon` VALUES (21922,'gokotai',9,0,250,250,250,2,1,227,157,0);       -- DMG:157 Delay:227
INSERT INTO `item_weapon` VALUES (21923,'debahocho',9,0,0,0,0,2,1,227,1,0);             -- DMG:1 Delay:227
INSERT INTO `item_weapon` VALUES (21924,'debahocho_+1',9,0,0,0,0,2,1,222,2,0);          -- DMG:2 Delay:222
INSERT INTO `item_weapon` VALUES (21925,'kunimitsu',9,0,0,0,0,2,1,227,151,0);             -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21926,'tsuru',9,0,0,0,0,2,1,190,131,0);                 -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21927,'yagyu_darkblade',9,0,0,0,0,2,1,227,156,0);       -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21928,'genshitanto',9,0,0,0,0,2,1,210,140,0);           -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21929,'dokoku',9,0,0,0,0,2,1,210,140,0);                -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21930,'dokoku',9,0,0,0,0,2,1,210,149,0);                -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21931,'dokoku',9,0,0,0,0,2,1,210,155,0);                -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21932,'dokoku',9,0,0,0,0,2,1,210,163,0);                -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21933,'yagyu_shortblade',9,0,0,0,0,2,1,227,1,0);      -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21934,'yagyu_shortblade_+1',9,0,0,0,0,2,1,222,2,0);   -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21935,'dathaba_blade',9,0,0,0,0,2,1,190,126,0);       -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21936,'yagyu_darkblade',9,0,0,0,0,2,1,227,173,0);     -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21937,'skia_shinobi-gatana',9,0,0,0,0,2,1,999,1,0);         -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21938,'arctus_shinobi-gatana',9,0,0,0,0,2,1,999,1,0);       -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21939,'telognophos_shinobi-gatana',9,0,0,0,0,2,1,999,1,0);  -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21940,'auge_shinobi-gatana',9,0,0,0,0,2,1,227,147,0);       -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21941,'daduchos_shinobi-gatana',9,0,0,0,0,2,1,222,148,0);   -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21942,'telopanos_shinobi-gatana',9,0,0,0,0,2,1,222,149,0);  -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21943,'skia_katana',10,0,0,0,0,2,1,999,1,0);                -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21944,'arctus_katana',10,0,0,0,0,2,1,999,1,0);              -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21945,'telognophos_katana',10,0,0,0,0,2,1,999,1,0);         -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21946,'auge_katana',10,0,0,0,0,2,1,450,292,0);              -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21947,'daduchos_katana',10,0,0,0,0,2,1,435,293,0);          -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21948,'telopanos_katana',10,0,0,0,0,2,1,435,294,0);         -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21949,'shaded_moogle_rod',11,0,0,0,0,3,1,288,1,0);    -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21950,'bud_rod',11,0,0,0,0,3,1,216,1,0);              -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21951,'shaded_moogle_rod_+1',11,0,0,0,0,3,1,280,2,0);  -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (21952,'zanmato_+2',10,0,0,0,0,2,1,464,354,0);         -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21953,'mutsu-no-kami_yoshiyuki',10,0,0,0,0,2,1,450,343,0);  -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21954,'amanomurakumo',10,0,269,269,228,2,1,437,308,0);
INSERT INTO `item_weapon` VALUES (21955,'kogarasumaru',10,0,269,269,228,2,1,450,281,0);
INSERT INTO `item_weapon` VALUES (21956,'masamune',10,0,269,269,228,2,1,437,308,0);
INSERT INTO `item_weapon` VALUES (21960,'ashijiro_no_tachi',10,0,228,228,188,2,1,450,231,0);
INSERT INTO `item_weapon` VALUES (21961,'ashi._no_tachi_+1',10,0,228,228,188,2,1,437,232,0);
INSERT INTO `item_weapon` VALUES (21962,'ethereal_tachi',10,0,0,0,0,2,1,450,1,0);          -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21963,'beryllium_tachi',10,0,228,228,188,2,1,420,274,0); -- DMG:274 Delay:420
INSERT INTO `item_weapon` VALUES (21964,'beryllium_tachi_+1',10,0,228,228,188,2,1,407,275,0); -- DMG:275 Delay:407
INSERT INTO `item_weapon` VALUES (21965,'zanmato',10,0,0,0,0,2,1,464,1,0);                -- DMG:1 Delay:464
INSERT INTO `item_weapon` VALUES (21966,'zanmato_+1',10,0,0,0,0,2,1,450,2,0);             -- DMG:2 Delay:450
INSERT INTO `item_weapon` VALUES (21967,'melon_slicer',10,0,0,0,0,2,1,450,1,0);           -- DMG:1 Delay:450
INSERT INTO `item_weapon` VALUES (21968,'saotome-no-tachi',10,0,242,242,228,2,1,450,300,0); -- DMG:300 Delay:450
INSERT INTO `item_weapon` VALUES (21969,'sakonji-no-tachi',10,0,255,255,242,2,1,437,301,0); -- DMG:301 Delay:437
INSERT INTO `item_weapon` VALUES (21970,'fusenaikyo',10,0,269,269,255,2,1,437,302,0);     -- DMG:302 Delay:437
INSERT INTO `item_weapon` VALUES (21971,'tokko_tachi',10,0,215,215,215,2,1,450,243,0);    -- DMG:243 Delay:450
INSERT INTO `item_weapon` VALUES (21972,'ajja_tachi',10,0,223,223,223,2,1,450,262,0);     -- DMG:262 Delay:450
INSERT INTO `item_weapon` VALUES (21973,'eletta_tachi',10,0,231,231,231,2,1,450,281,0);   -- DMG:281 Delay:450
INSERT INTO `item_weapon` VALUES (21974,'kaja_tachi',10,0,242,242,242,2,1,450,300,0);     -- DMG:300 Delay:450
INSERT INTO `item_weapon` VALUES (21975,'hachimonji',10,0,250,250,250,2,1,450,318,0);     -- DMG:318 Delay:450
INSERT INTO `item_weapon` VALUES (21976,'voluspa_tachi',10,0,215,215,215,2,1,450,243,0);
INSERT INTO `item_weapon` VALUES (21977,'mutsunokami',10,0,0,0,0,2,1,450,1,0);            -- DMG:1 Delay:450
INSERT INTO `item_weapon` VALUES (21978,'mutsunokami_+1',10,0,0,0,0,2,1,437,2,0);          -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21979,'gekkei',10,0,0,0,0,2,1,450,300,0);                  -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21980,'zanmato_+2',10,0,0,0,0,2,1,464,320,0);              -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21981,'mutsu-no-kami_yoshiyuki',10,0,0,0,0,2,1,450,310,0); -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21982,'genshito',10,0,0,0,0,2,1,437,292,0);                -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21983,'kusanagi-no-tsurugi',10,0,0,0,0,2,1,437,292,0);     -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21984,'kusanagi-no-tsurugi',10,0,0,0,0,2,1,437,310,0);     -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21985,'kusanagi-no-tsurugi',10,0,0,0,0,2,1,437,323,0);     -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21986,'kusanagi-no-tsurugi',10,0,0,0,0,2,1,437,340,0);     -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21990,'dathaba_tachi',10,0,0,0,0,2,1,420,280,0);        -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21991,'wizards_rod',11,0,0,0,0,3,1,216,165,0);          -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21992,'dathaba_wand',11,0,0,0,0,3,1,216,144,0);         -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21993,'erudites_staff',12,0,0,0,0,3,1,412,1,0);
INSERT INTO `item_weapon` VALUES (21994,'erudites_staff_+1',12,0,0,0,0,3,1,399,2,0);
INSERT INTO `item_weapon` VALUES (21995,'mavens_staff',12,0,0,0,0,3,1,288,1,0);           -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21996,'magicians_rod',11,0,0,0,0,3,1,216,1,0);          -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21997,'magicians_rod_+1',11,0,0,0,0,3,1,210,2,0);       -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21998,'lorg_mor',11,0,0,0,0,3,1,308,240,0);          -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (21999,'prime_maul',11,0,0,0,0,3,1,308,206,0);        -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22000,'lorg_mor',11,0,0,0,0,3,1,308,206,0);          -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22001,'lorg_mor',11,0,0,0,0,3,1,308,218,0);          -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22002,'lorg_mor',11,0,0,0,0,3,1,308,227,0);          -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22003,'arthros_scepter',11,0,0,0,0,3,1,288,1,0);  -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22004,'soulflayers_wand',11,0,0,0,0,3,1,264,1,0); -- DMG:1 Delay:264
INSERT INTO `item_weapon` VALUES (22005,'burrowers_wand',11,0,0,0,0,3,1,264,1,0);   -- DMG:1 Delay:264
INSERT INTO `item_weapon` VALUES (22006,'voluspa_hammer',11,0,215,215,215,3,1,340,184,0);
INSERT INTO `item_weapon` VALUES (22015,'arasy_rod',11,0,242,242,215,3,1,288,148,0);
INSERT INTO `item_weapon` VALUES (22016,'arasy_rod_+1',11,0,242,242,215,3,1,280,149,0);
INSERT INTO `item_weapon` VALUES (22017,'seika_uchiwa',11,0,0,0,0,3,1,216,1,0);
INSERT INTO `item_weapon` VALUES (22018,'seika_uchiwa_+1',11,0,0,0,0,3,1,210,2,0);
INSERT INTO `item_weapon` VALUES (22019,'jingly_rod',11,0,0,0,0,3,1,216,1,0);
INSERT INTO `item_weapon` VALUES (22020,'jingly_rod_+1',11,0,0,0,0,3,1,210,2,0);
INSERT INTO `item_weapon` VALUES (22021,'ames',11,0,242,242,215,3,1,216,141,0);
INSERT INTO `item_weapon` VALUES (22022,'ames_+1',11,0,242,242,215,3,1,210,142,0);
INSERT INTO `item_weapon` VALUES (22023,'beryllium_mace',11,0,242,242,188,3,1,300,195,0);    -- DMG:195 Delay:300
INSERT INTO `item_weapon` VALUES (22024,'beryllium_mace_+1',11,0,242,242,188,3,1,291,196,0); -- DMG:196 Delay:291
INSERT INTO `item_weapon` VALUES (22025,'raetic_rod',11,0,215,215,242,3,1,288,192,0);        -- DMG:192 Delay:288
INSERT INTO `item_weapon` VALUES (22026,'raetic_rod_+1',11,0,215,215,242,3,1,280,193,0);     -- DMG:193 Delay:280
INSERT INTO `item_weapon` VALUES (22027,'tokko_rod',11,0,215,215,215,3,1,288,156,0);         -- DMG:156 Delay:288
INSERT INTO `item_weapon` VALUES (22028,'ajja_rod',11,0,223,223,223,3,1,288,168,0);          -- DMG:168 Delay:288
INSERT INTO `item_weapon` VALUES (22029,'eletta_rod',11,0,231,231,231,3,1,288,176,0);        -- DMG:176 Delay:288
INSERT INTO `item_weapon` VALUES (22030,'kaja_rod',11,0,242,242,242,3,1,288,188,0);          -- DMG:188 Delay:288
INSERT INTO `item_weapon` VALUES (22031,'maxentius',11,0,250,250,250,3,1,288,200,0);         -- DMG:200 Delay:288
INSERT INTO `item_weapon` VALUES (22032,'thunder_hammer',11,0,0,0,0,3,1,216,1,0);             -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22033,'clerics_wand',11,0,228,228,242,3,1,288,192,0);      -- DMG:192 Delay:288
INSERT INTO `item_weapon` VALUES (22034,'piety_wand',11,0,242,242,255,3,1,280,193,0);        -- DMG:193 Delay:280
INSERT INTO `item_weapon` VALUES (22035,'asclepius',11,0,255,255,269,3,1,280,194,0);         -- DMG:194 Delay:280
INSERT INTO `item_weapon` VALUES (22036,'bagua_wand',11,0,228,228,242,3,1,288,192,0);        -- DMG:192 Delay:288
INSERT INTO `item_weapon` VALUES (22037,'sifang_wand',11,0,242,242,255,3,1,280,193,0);       -- DMG:193 Delay:280
INSERT INTO `item_weapon` VALUES (22038,'bhima',11,0,255,255,269,3,1,280,194,0);             -- DMG:194 Delay:280
INSERT INTO `item_weapon` VALUES (22039,'floral_hagoita',11,0,0,0,0,3,1,264,2,0);            -- DMG:2 Delay:264
INSERT INTO `item_weapon` VALUES (22040,'daybreak',11,0,228,228,242,3,1,216,150,0);
INSERT INTO `item_weapon` VALUES (22041,'bunzis_rod',11,0,0,0,0,3,1,216,144,0);                 -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22042,'wizards_rod',11,0,250,250,250,3,1,216,149,0);
INSERT INTO `item_weapon` VALUES (22043,'apkallu_scepter',11,0,0,0,0,3,1,216,1,0);   -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22044,'tengu_war_fan',11,0,0,0,0,3,1,216,1,0);     -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22045,'feline_hagoita',11,0,0,0,0,3,1,264,2,0);    -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22046,'feline_hagoita_+1',11,0,0,0,0,3,1,257,3,0); -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22047,'korrigan_mallet',11,0,0,0,0,3,1,288,1,0);   -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22048,'adenium_mallet',11,0,0,0,0,3,1,288,1,0);    -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22049,'citrullus_mallet',11,0,0,0,0,3,1,288,1,0);  -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22050,'chac-chacs',11,0,0,0,0,3,1,288,1,0);        -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22051,'lycopodium_mallet',11,0,0,0,0,3,1,288,1,0); -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22052,'summer_uchiwa',11,0,0,0,0,3,1,216,1,0);     -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22053,'ethereal_club',11,0,0,0,0,3,1,288,1,0);    -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22054,'grioavolr',12,0,242,242,228,3,1,366,202,0);
INSERT INTO `item_weapon` VALUES (22055,'oranyan',12,0,242,242,228,3,1,366,230,0);
INSERT INTO `item_weapon` VALUES (22056,'gozuki_mezuki',12,0,242,242,188,3,1,412,266,0);
INSERT INTO `item_weapon` VALUES (22057,'contemplator',12,0,242,242,228,3,1,402,231,0);
INSERT INTO `item_weapon` VALUES (22058,'contemplator_+1',12,0,242,242,228,3,1,390,232,0);
INSERT INTO `item_weapon` VALUES (22060,'claustrum',12,0,269,269,269,3,1,390,275,0);
INSERT INTO `item_weapon` VALUES (22061,'tupsimati',12,0,269,269,269,3,1,402,251,0);
INSERT INTO `item_weapon` VALUES (22062,'laevateinn',12,0,269,269,269,3,1,402,251,0);
INSERT INTO `item_weapon` VALUES (22063,'nirvana',12,0,269,269,269,3,1,402,251,0);
INSERT INTO `item_weapon` VALUES (22064,'hvergelmir',12,0,269,269,269,3,1,390,275,0);
INSERT INTO `item_weapon` VALUES (22065,'aern_staff',12,0,0,0,0,3,1,366,1,0);    -- DMG:1 Delay:366
INSERT INTO `item_weapon` VALUES (22066,'aern_staff_ii',12,0,0,0,0,3,1,366,1,0); -- DMG:1 Delay:366
INSERT INTO `item_weapon` VALUES (22067,'levin',12,0,0,0,0,3,1,366,1,0);         -- DMG:1 Delay:366
INSERT INTO `item_weapon` VALUES (22068,'savage._pole',12,0,0,0,0,3,1,366,1,0);  -- DMG:1 Delay:366
INSERT INTO `item_weapon` VALUES (22069,'hapy_staff',12,0,0,0,0,3,1,366,1,0);    -- DMG:1 Delay:366
INSERT INTO `item_weapon` VALUES (22070,'ranine_staff',12,0,0,0,0,3,1,366,1,0);  -- DMG:1 Delay:366
INSERT INTO `item_weapon` VALUES (22071,'profane_staff',12,0,0,0,0,3,1,366,1,0);  -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22072,'lamia_staff',12,0,0,0,0,3,1,366,1,0);   -- DMG:1 Delay:366
INSERT INTO `item_weapon` VALUES (22074,'arasy_staff',12,0,242,242,228,3,1,366,188,0);
INSERT INTO `item_weapon` VALUES (22075,'arasy_staff_+1',12,0,242,242,228,3,1,356,189,0);
INSERT INTO `item_weapon` VALUES (22076,'was',12,0,242,242,188,3,1,366,238,0);
INSERT INTO `item_weapon` VALUES (22077,'was_+1',12,0,242,242,188,3,1,356,239,0);
INSERT INTO `item_weapon` VALUES (22078,'exalted_staff',12,0,242,242,188,3,1,412,268,0);  -- DMG:268 Delay:412
INSERT INTO `item_weapon` VALUES (22079,'exalted_staff_+1',12,0,242,242,188,3,1,399,269,0); -- DMG:269 Delay:399
INSERT INTO `item_weapon` VALUES (22080,'raetic_staff',12,0,215,215,242,3,1,366,244,0);   -- DMG:244 Delay:366
INSERT INTO `item_weapon` VALUES (22081,'raetic_staff_+1',12,0,215,215,242,3,1,356,245,0); -- DMG:245 Delay:356
INSERT INTO `item_weapon` VALUES (22082,'tokko_staff',12,0,215,215,215,3,1,366,198,0);    -- DMG:198 Delay:366
INSERT INTO `item_weapon` VALUES (22083,'ajja_staff',12,0,223,223,223,3,1,366,213,0);     -- DMG:213 Delay:366
INSERT INTO `item_weapon` VALUES (22084,'eletta_staff',12,0,231,231,231,3,1,366,223,0);   -- DMG:223 Delay:366
INSERT INTO `item_weapon` VALUES (22085,'kaja_staff',12,0,242,242,242,3,1,366,238,0);     -- DMG:238 Delay:366
INSERT INTO `item_weapon` VALUES (22086,'xoanon',12,0,250,250,250,3,1,366,254,0);         -- DMG:254 Delay:366
INSERT INTO `item_weapon` VALUES (22087,'malignance_pole',12,0,255,255,215,3,1,412,286,0); -- DMG:286 Delay:412
INSERT INTO `item_weapon` VALUES (22088,'voluspa_pole',12,0,215,215,215,3,1,402,217,0);
INSERT INTO `item_weapon` VALUES (22089,'sophistry',12,0,0,0,0,3,1,366,1,0);
INSERT INTO `item_weapon` VALUES (22090,'ethereal_staff',12,0,0,0,0,3,1,366,1,0);         -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22091,'sorcerers_staff',12,0,228,228,242,3,1,412,274,0); -- DMG:274 Delay:412
INSERT INTO `item_weapon` VALUES (22092,'archmages_staff',12,0,242,242,255,3,1,399,275,0); -- DMG:275 Delay:399
INSERT INTO `item_weapon` VALUES (22093,'kaumodaki',12,0,255,255,269,3,1,399,276,0);      -- DMG:276 Delay:399
INSERT INTO `item_weapon` VALUES (22094,'summoners_staff',12,0,228,228,242,3,1,412,274,0); -- DMG:274 Delay:412
INSERT INTO `item_weapon` VALUES (22095,'glyphic_staff',12,0,242,242,255,3,1,399,275,0);  -- DMG:275 Delay:399
INSERT INTO `item_weapon` VALUES (22096,'draumstafir',12,0,255,255,269,3,1,399,276,0);    -- DMG:276 Delay:399
INSERT INTO `item_weapon` VALUES (22097,'argute_staff',12,0,228,228,242,3,1,412,274,0);   -- DMG:274 Delay:412
INSERT INTO `item_weapon` VALUES (22098,'pedagogy_staff',12,0,242,242,255,3,1,399,275,0); -- DMG:275 Delay:399
INSERT INTO `item_weapon` VALUES (22099,'musa',12,0,255,255,269,3,1,399,276,0);           -- DMG:276 Delay:399
INSERT INTO `item_weapon` VALUES (22100,'mpacas_staff',12,0,242,242,255,3,1,402,268,0); -- DMG:268 Delay:402
INSERT INTO `item_weapon` VALUES (22101,'pandits_staff',12,0,269,269,269,3,1,412,284,0);
INSERT INTO `item_weapon` VALUES (22102,'prime_staff',12,0,0,0,0,3,1,390,261,0);       -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22103,'opashoro',12,0,0,0,0,3,1,390,261,0);          -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22104,'opashoro',12,0,0,0,0,3,1,390,276,0);          -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22105,'opashoro',12,0,0,0,0,3,1,390,288,0);          -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22106,'opashoro',12,0,0,0,0,3,1,390,304,0);          -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22107,'ullr',25,0,250,0,0,1,1,360,178,0);         -- DMG:178 Delay:360
INSERT INTO `item_weapon` VALUES (22108,'tokko_bow',25,0,215,0,0,1,1,360,136,0);    -- DMG:136 Delay:360
INSERT INTO `item_weapon` VALUES (22109,'ajja_bow',25,0,223,0,0,1,1,360,147,0);     -- DMG:147 Delay:360
INSERT INTO `item_weapon` VALUES (22110,'eletta_bow',25,0,231,0,0,1,1,360,157,0);   -- DMG:157 Delay:360
INSERT INTO `item_weapon` VALUES (22111,'kaja_bow',25,0,242,0,0,1,1,360,164,0);     -- DMG:164 Delay:360
INSERT INTO `item_weapon` VALUES (22112,'mizukage-no-yumi',25,4,0,0,0,1,1,524,1,0); -- DMG:1 Delay:524
INSERT INTO `item_weapon` VALUES (22113,'teller',25,4,242,0,0,1,1,600,270,0);
INSERT INTO `item_weapon` VALUES (22114,'steinthor',25,4,242,0,0,1,1,600,290,0);
INSERT INTO `item_weapon` VALUES (22115,'yoichinoyumi',25,4,269,0,0,1,1,524,303,0);
INSERT INTO `item_weapon` VALUES (22116,'gandiva',25,4,269,0,0,1,1,490,286,0);
INSERT INTO `item_weapon` VALUES (22117,'fail-not',25,4,269,0,0,1,1,600,330,0);
INSERT INTO `item_weapon` VALUES (22118,'venery_bow',25,4,242,0,0,1,1,600,243,0);
INSERT INTO `item_weapon` VALUES (22119,'wochowsen',26,0,242,0,0,1,1,288,135,0);
INSERT INTO `item_weapon` VALUES (22120,'imati',26,0,242,0,0,1,1,432,145,0);
INSERT INTO `item_weapon` VALUES (22121,'imati_+1',26,0,242,0,0,1,1,424,146,0);
INSERT INTO `item_weapon` VALUES (22122,'arasy_bow',25,4,242,0,0,1,1,540,226,0);
INSERT INTO `item_weapon` VALUES (22123,'arasy_bow_+1',25,4,242,0,0,1,1,524,227,0);
INSERT INTO `item_weapon` VALUES (22124,'artemiss_bow',25,4,0,0,0,1,1,360,1,0);           -- DMG:1 Delay:360
INSERT INTO `item_weapon` VALUES (22125,'exalted_bow',25,0,228,0,0,1,1,360,205,0);        -- DMG:205 Delay:360
INSERT INTO `item_weapon` VALUES (22126,'exalted_bow_+1',25,0,228,0,0,1,1,351,206,0);     -- DMG:206 Delay:351
INSERT INTO `item_weapon` VALUES (22127,'raetic_bow',25,0,242,0,0,1,1,360,210,0);         -- DMG:210 Delay:360
INSERT INTO `item_weapon` VALUES (22128,'raetic_bow_+1',25,0,242,0,0,1,1,351,211,0);      -- DMG:211 Delay:351
INSERT INTO `item_weapon` VALUES (22129,'yoichinoyumi',25,4,269,0,0,1,1,524,303,0);       -- DMG:303 Delay:524
INSERT INTO `item_weapon` VALUES (22130,'gandiva',25,4,269,0,0,1,1,490,286,0);            -- DMG:286 Delay:490
INSERT INTO `item_weapon` VALUES (22131,'fail-not',25,4,269,0,0,1,1,600,330,0);           -- DMG:330 Delay:600
INSERT INTO `item_weapon` VALUES (22132,'artemiss_bow_+1',25,4,0,0,0,1,1,351,2,0);         -- DMG:2 Delay:351
INSERT INTO `item_weapon` VALUES (22133,'voluspa_bow',25,4,215,0,0,1,1,540,204,0);
INSERT INTO `item_weapon` VALUES (22134,'holliday',26,1,242,0,0,1,1,600,107,0);
INSERT INTO `item_weapon` VALUES (22135,'arasy_gun',26,1,242,0,0,1,1,600,107,0);
INSERT INTO `item_weapon` VALUES (22136,'arasy_gun_+1',26,1,242,0,0,1,1,582,108,0);
INSERT INTO `item_weapon` VALUES (22137,'exalted_c.bow',26,0,242,0,0,1,1,232,110,0);      -- DMG:110 Delay:232
INSERT INTO `item_weapon` VALUES (22138,'exalted_c.bow_+1',26,0,242,0,0,1,1,227,111,0);   -- DMG:111 Delay:227
INSERT INTO `item_weapon` VALUES (22139,'gastraphetes',26,0,269,0,0,1,1,432,176,0);       -- DMG:176 Delay:432
INSERT INTO `item_weapon` VALUES (22140,'annihilator',26,1,269,0,0,1,1,582,143,0);        -- DMG:143 Delay:582
INSERT INTO `item_weapon` VALUES (22141,'death_penalty',26,1,269,0,0,1,1,480,101,0);      -- DMG:101 Delay:480
INSERT INTO `item_weapon` VALUES (22142,'armageddon',26,1,269,0,0,1,1,582,143,0);         -- DMG:143 Delay:582
INSERT INTO `item_weapon` VALUES (22143,'fomalhaut',26,1,269,0,0,1,1,600,167,0);          -- DMG:167 Delay:600
INSERT INTO `item_weapon` VALUES (22144,'voluspa_gun',26,0,215,0,0,1,1,600,113,0);
INSERT INTO `item_weapon` VALUES (22145,'artemiss_bow_+2',25,4,269,0,0,1,1,540,276,0);
INSERT INTO `item_weapon` VALUES (22146,'ethereal_bow',25,0,0,0,0,1,1,540,1,0);           -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22147,'scouts_crossbow',26,0,242,0,0,1,1,288,126,0); -- DMG:126 Delay:288
INSERT INTO `item_weapon` VALUES (22148,'arke_crossbow',26,0,255,0,0,1,1,280,127,0);   -- DMG:127 Delay:280
INSERT INTO `item_weapon` VALUES (22149,'sharanga',26,0,269,0,0,1,1,280,128,0);        -- DMG:128 Delay:280
INSERT INTO `item_weapon` VALUES (22150,'gletis_crossbow',26,0,0,0,0,1,1,432,115,0);      -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22151,'mpacas_bow',25,0,0,0,0,1,1,540,271,0);           -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22152,'exeter',26,0,0,0,0,1,1,600,150,0);               -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22153,'silver_gun',26,1,0,0,0,1,1,600,1,0);          -- DMG:1 Delay:600
INSERT INTO `item_weapon` VALUES (22154,'silver_gun_+1',26,1,0,0,0,1,1,582,2,0);       -- DMG:2 Delay:582
INSERT INTO `item_weapon` VALUES (22155,'prime_bow',25,0,0,0,0,1,1,524,277,0);            -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22156,'pinaka',25,0,0,0,0,1,1,524,277,0);               -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22157,'pinaka',25,0,0,0,0,1,1,524,293,0);               -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22158,'pinaka',25,0,0,0,0,1,1,524,309,0);               -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22159,'prime_gun',26,0,0,0,0,1,1,582,128,0);            -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22160,'earp',26,0,0,0,0,1,1,582,128,0);                 -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22161,'earp',26,0,0,0,0,1,1,582,139,0);                 -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22162,'earp',26,0,0,0,0,1,1,582,151,0);                 -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22163,'pinaka',25,0,0,0,0,1,1,524,324,0);               -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22164,'earp',26,0,0,0,0,1,1,582,162,0);                 -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22165,'ethereal_gun',26,0,0,0,0,1,1,600,1,0);        -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22166,'dathaba_bow',25,0,0,0,0,1,1,360,210,0);       -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22167,'dathaba_crossbow',26,0,0,0,0,1,1,288,128,0);  -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22168,'pandits_staff',12,0,0,0,0,3,1,412,314,0);     -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22169,'artemiss_bow_+2',25,0,0,0,0,1,1,540,336,0);   -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22170,'exeter',26,0,0,0,0,1,1,600,160,0);            -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22171,'skia_bow',25,0,0,0,0,0,1,999,1,0);            -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22172,'arctus_bow',25,0,0,0,0,0,1,999,1,0);          -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22173,'telognophos_bow',25,0,0,0,0,0,1,999,1,0);     -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22174,'auge_bow',25,0,0,0,0,0,1,600,314,0);          -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22175,'daduchos_bow',25,0,0,0,0,0,1,582,315,0);      -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22176,'telopanos_bow',25,0,0,0,0,0,1,582,316,0);     -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22177,'skia_sword',3,0,0,0,0,2,1,999,1,0);           -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22178,'arctus_sword',3,0,0,0,0,2,1,999,1,0);         -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22179,'telognophos_sword',3,0,0,0,0,2,1,999,1,0);    -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22180,'auge_sword',3,0,0,0,0,2,1,264,171,0);         -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22181,'daduchos_sword',3,0,0,0,0,2,1,258,172,0);     -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22182,'telopanos_sword',3,0,0,0,0,2,1,258,173,0);    -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22183,'skia_saber',3,0,0,0,0,2,1,999,1,0);           -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22184,'arctus_saber',3,0,0,0,0,2,1,999,1,0);         -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22185,'telognophos_saber',3,0,0,0,0,2,1,999,1,0);    -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22186,'auge_saber',3,0,0,0,0,2,1,240,155,0);         -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22187,'daduchos_saber',3,0,0,0,0,2,1,233,156,0);     -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22188,'telopanos_saber',3,0,0,0,0,2,1,233,157,0);    -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22189,'prophetic_sword',3,0,0,0,0,2,1,221,153,0);    -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22190,'prophetic_club',11,0,0,0,0,3,1,315,218,0);    -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22194,'dathaba_staff',12,0,0,0,0,3,1,399,266,0);     -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22195,'flanged_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (22196,'alber_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (22197,'niobid_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (22198,'potent_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (22199,'thrace_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (22200,'clerisy_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (22201,'clerisy_strap_+1',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (22202,'irenic_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (22203,'irenic_strap_+1',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (22204,'nepenthe_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (22205,'nepenthe_grip_+1',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (22206,'gracile_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (22207,'gracile_grip_+1',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (22208,'mensch_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (22209,'mensch_strap_+1',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (22210,'elan_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (22211,'elan_strap_+1',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (22212,'utu_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (22213,'enki_strap',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (22214,'tokko_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (22215,'ajja_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (22216,'eletta_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (22217,'kaja_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (22218,'khonsu',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (22219,'voluspa_grip',0,0,0,0,0,1,1,999,1,0);
INSERT INTO `item_weapon` VALUES (22220,'skia_maul',11,0,0,0,0,3,1,999,1,0);            -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22221,'arctus_maul',11,0,0,0,0,3,1,999,1,0);          -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22222,'telognophos_maul',11,0,0,0,0,3,1,999,1,0);     -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22223,'auge_maul',11,0,0,0,0,3,1,340,221,0);          -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22224,'daduchos_maul',11,0,0,0,0,3,1,334,222,0);      -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22225,'telopanos_maul',11,0,0,0,0,3,1,334,223,0);     -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22226,'skia_staff',12,0,0,0,0,3,1,999,1,0);           -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22227,'arctus_staff',12,0,0,0,0,3,1,999,1,0);         -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22228,'telognophos_staff',12,0,0,0,0,3,1,999,1,0);    -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22229,'auge_staff',12,0,0,0,0,3,1,366,238,0);         -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22230,'daduchos_staff',12,0,0,0,0,3,1,356,239,0);     -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22231,'telopanos_staff',12,0,0,0,0,3,1,356,240,0);    -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22232,'skia_claymore',4,0,0,0,0,2,1,999,1,0);         -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22233,'arctus_claymore',4,0,0,0,0,2,1,999,1,0);       -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22234,'telognophos_claymore',4,0,0,0,0,2,1,999,1,0);  -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22235,'auge_claymore',4,0,0,0,0,2,1,480,312,0);       -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22236,'daduchos_claymore',4,0,0,0,0,2,1,466,313,0);   -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22237,'telopanos_claymore',4,0,0,0,0,2,1,466,314,0);  -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22238,'travesty',4,0,0,0,0,2,1,430,258,0);            -- TODO: ilvl_skill/parry/macc, dmgType
INSERT INTO `item_weapon` VALUES (22249,'miracle_cheer',42,0,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (22250,'seraphic_ampulla',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (22251,'grenade_core',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (22252,'sapience_orb',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (22253,'falcon_eye',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (22254,'seething_bomblet',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (22255,'seeth._bomblet_+1',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (22256,'jokushunoibuki',27,0,242,0,0,1,1,276,300,0);
INSERT INTO `item_weapon` VALUES (22257,'genmeinoibuki',27,0,242,0,0,1,1,276,300,0);
INSERT INTO `item_weapon` VALUES (22258,'shukuyunoibuki',27,0,242,0,0,1,1,276,300,0);
INSERT INTO `item_weapon` VALUES (22259,'kobonoibuki',27,0,242,0,0,1,1,276,300,0);
INSERT INTO `item_weapon` VALUES (22260,'e._animator_ii',0,11,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (22261,'divinator_ii',0,11,0,0,0,0,1,240,0,0);
INSERT INTO `item_weapon` VALUES (22262,'amar_cluster',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (22263,'hydrocera',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (22264,'mantoptera_eye',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (22265,'elis_tome',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (22266,'antitail',27,0,242,0,0,1,1,265,70,0);
INSERT INTO `item_weapon` VALUES (22267,'antitail_+1',27,0,242,0,0,1,1,252,71,0);
INSERT INTO `item_weapon` VALUES (22268,'homiliary',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (22269,'barathrum',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (22270,'expeditious_pinion',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (22271,'pemphredo_tathlum',0,0,0,0,0,0,1,999,0,0);
INSERT INTO `item_weapon` VALUES (22275,'pamama_peel',27,0,0,0,0,1,1,800,1,0);
INSERT INTO `item_weapon` VALUES (22276,'sasuke_shuriken',27,3,242,0,0,1,1,192,99,0);
INSERT INTO `item_weapon` VALUES (22277,'sasuke_shuriken_+1',27,3,242,0,0,1,1,188,100,0);
INSERT INTO `item_weapon` VALUES (22278,'staunch_tathlum',0,0,0,0,0,0,1,0,0,0);           -- Resistance to all status ailments +10 Spellcasting interruption rate -10% Damage taken -2%
INSERT INTO `item_weapon` VALUES (22279,'staunch_tathlum_+1',0,0,0,0,0,0,1,0,0,0);        -- Resistance to all status ailments +11 Spellcasting interruption rate -11% Damage taken -3%
INSERT INTO `item_weapon` VALUES (22280,'yamarang',0,0,0,0,0,0,1,0,0,0);                  -- Accuracy+15 Magic Accuracy+15 Evasion+15 Magic Evasion+15 "Store TP"+3 "Waltz" potency +5%
INSERT INTO `item_weapon` VALUES (22281,'knobkierrie',0,0,0,0,0,0,1,0,0,0);               -- Attack+23 Weapon skill damage +6%
INSERT INTO `item_weapon` VALUES (22282,'grudge',27,0,0,0,0,1,1,294,1,0);                 -- DMG:1 Delay:294
INSERT INTO `item_weapon` VALUES (22283,'marvelous_cheer',0,0,0,0,0,0,1,240,0,0);         -- Says "Wind Instrument" but is actually cosmetic and should not unlock singing skill or a second song for sub BRD
INSERT INTO `item_weapon` VALUES (22284,'abdhaljs_tome',0,0,0,0,0,0,1,0,0,0);             -- A copy of a book written by the great Abdhaljs. He has the only original copy. Hallmark Bonus: +200% Gallantry Bonus: +200%
INSERT INTO `item_weapon` VALUES (22285,'beryllium_bolt',26,0,0,0,0,1,1,192,108,0);       -- DMG:108 Delay:192 Ranged Attack+12
INSERT INTO `item_weapon` VALUES (22286,'c._palug_stone',0,0,0,0,0,0,0,0,0,0);
INSERT INTO `item_weapon` VALUES (22287,'scouts_bolt',26,0,0,0,0,1,1,192,156,0);          -- DMG:156 Delay:192 Ranged Accuracy+25 Magic Accuracy+25 "Recycle"+20 Additional effect: Light damage
INSERT INTO `item_weapon` VALUES (22288,'mandragora_pouch',0,0,0,0,0,0,0,0,0,0);
INSERT INTO `item_weapon` VALUES (22289,'voluspa_arrow',25,0,0,0,0,1,1,90,105,0);
INSERT INTO `item_weapon` VALUES (22290,'voluspa_bolt',26,0,0,0,0,1,1,192,132,0);
INSERT INTO `item_weapon` VALUES (22291,'voluspa_bullet',26,0,0,0,0,1,1,240,270,0);
INSERT INTO `item_weapon` VALUES (22292,'date_shuriken',27,3,0,0,0,1,1,192,125,0);
INSERT INTO `item_weapon` VALUES (22293,'hauksbok_arrow',25,0,0,0,0,1,1,90,110,0);
INSERT INTO `item_weapon` VALUES (22294,'hauksbok_bolt',26,0,0,0,0,1,1,192,156,0);
INSERT INTO `item_weapon` VALUES (22295,'hauksbok_bullet',26,0,0,0,0,1,1,240,300,0);
INSERT INTO `item_weapon` VALUES (22296,'voluspa_tathlum',0,0,0,0,0,1,1,999,0,0);
INSERT INTO `item_weapon` VALUES (22297,'aurgelmir_orb',0,0,0,0,0,1,1,999,0,0);
INSERT INTO `item_weapon` VALUES (22298,'aurgelmir_orb_+1',0,0,0,0,0,1,1,999,0,0);
INSERT INTO `item_weapon` VALUES (22299,'per._lucky_egg',0,0,0,0,0,1,1,999,0,0);
INSERT INTO `item_weapon` VALUES (22300,'crepuscular_pebble',0,0,0,0,0,0,0,0,0,0);
INSERT INTO `item_weapon` VALUES (22301,'sroda_tathlum',0,0,0,0,0,0,1,999,1,0);     -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22302,'oshashas_treatise',0,0,0,0,0,0,1,999,1,0); -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22303,'prime_horn',42,0,0,0,0,0,1,240,1,0);        -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22304,'loughnashade',42,0,0,0,0,0,1,240,1,0);      -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22305,'loughnashade',42,0,0,0,0,0,1,240,1,0);      -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22306,'loughnashade',42,0,0,0,0,0,1,240,1,0);      -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22307,'loughnashade',42,0,0,0,0,0,1,240,1,0);      -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22308,'bayeux_bullet',26,0,0,0,0,1,1,240,315,0);     -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22309,'bayeux_arrow',25,0,0,0,0,1,1,90,116,0);      -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22310,'hoxne_ampulla',0,0,0,0,0,0,1,999,0,0);     -- TODO: Not implemented
INSERT INTO `item_weapon` VALUES (22311,'prophetica',0,0,0,0,0,0,1,240,0,0);        -- TODO: Not implemented

/*!40000 ALTER TABLE `item_weapon` ENABLE KEYS */;
UNLOCK TABLES;
/*!40103 SET TIME_ZONE=@OLD_TIME_ZONE */;

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40101 SET CHARACTER_SET_CLIENT=@OLD_CHARACTER_SET_CLIENT */;
/*!40101 SET CHARACTER_SET_RESULTS=@OLD_CHARACTER_SET_RESULTS */;
/*!40101 SET COLLATION_CONNECTION=@OLD_COLLATION_CONNECTION */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
