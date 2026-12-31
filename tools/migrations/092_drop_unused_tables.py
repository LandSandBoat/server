import mariadb

DROPPED_TABLES = [
    "abilities",
    "abilities_charges",
    "automaton_abilities",
    "automaton_spells",
    "blue_spell_list",
    "blue_spell_mods",
    "blue_traits",
    "cheat_types",
    "exp_base",
    "gardening_results",
    "guild_shops",
    "instance_entities",
    "instance_list",
    "item_basic",
    "item_equipment",
    "item_furnishing",
    "item_latents",
    "item_mods",
    "item_mods_pet",
    "item_puppet",
    "item_usable",
    "item_weapon",
    "job_point_gifts",
    "job_points",
    "merits",
    "mob_droplist",
    "mob_groups",
    "mob_pool_mods",
    "mob_pools",
    "mob_resistances",
    "mob_skill_lists",
    "mob_skills",
    "mob_spawn_points",
    "mob_spawn_slots",
    "mob_species_mods",
    "mob_species_system",
    "mob_spell_lists",
    "monstrosity_exp_table",
    "monstrosity_instinct_mods",
    "monstrosity_instincts",
    "monstrosity_species",
    "monstrosity_tp_skills",
    "npc_list",
    "pet_list",
    "pet_name",
    "pet_skills",
    "skill_caps",
    "skill_ranks",
    "spell_list",
    "status_effects",
    "synergy_recipes",
    "synth_recipes",
    "traits",
    "transport",
    "water_points",
    "weapon_skills",
    "zone_weather",
    "zonelines",
]

DROPPED_ZONE_SETTINGS_COLUMNS = [
    "zonetype",
    "music_day",
    "music_night",
    "battlesolo",
    "battlemulti",
    "restriction",
    "tax",
    "misc",
]


def migration_name():
    return "Drop tables and zone_settings columns the server no longer reads"


def check_preconditions(cur):
    return


def needs_to_run(cur):
    cur.execute("SHOW TABLES;")
    if any(row[0] in DROPPED_TABLES for row in cur.fetchall()):
        return True

    cur.execute("SHOW COLUMNS FROM `zone_settings`;")
    return any(row[0] in DROPPED_ZONE_SETTINGS_COLUMNS for row in cur.fetchall())


def migrate(cur, db):
    try:
        for table in DROPPED_TABLES:
            cur.execute(f"DROP TABLE IF EXISTS `{table}`;")

        for column in DROPPED_ZONE_SETTINGS_COLUMNS:
            cur.execute(f"ALTER TABLE `zone_settings` DROP COLUMN IF EXISTS `{column}`;")

        db.commit()
    except mariadb.Error as err:
        print("Something went wrong: {}".format(err))
