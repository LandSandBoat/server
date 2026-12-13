------------------------------------
-- Seekers of Adoulin Job SQL Adjustments
-- This module reverts relevant SQL tables for jobs to their pre-SoA values
------------------------------------

------------------------------------
-- Dragoon
-- Source: https://forum.square-enix.com/ffxi/threads/44090-Sep-9-2014-%28JST%29-Version-Update
------------------------------------

-- Wyvern Breath: Revert activation time from 1 second to 3 seconds
-- TODO: Revert skill prepare animation to display skill ready spikes
UPDATE pet_skills SET pet_prepare_time = 3000 WHERE pet_skill_name IN (
    'healing_breath',
    'healing_breath_ii',
    'healing_breath_iii',
    'healing_breath_iv',
    'remove_poison',
    'remove_blindness',
    'remove_paralysis',
    'remove_curse',
    'remove_disease',
    'flame_breath',
    'frost_breath',
    'gust_breath',
    'sand_breath',
    'lightning_breath',
    'hydro_breath'
);

-- Remove skill chain properties from jugpet skills.
-- These were added Febuary 19th, 2015
-- https://wiki.ffo.jp/html/32665.html
UPDATE pet_skills SET primary_sc = 0, secondary_sc = 0, tertiary_sc = 0 WHERE pet_skill_name IN (
    'foot_kick',
    'whirl_claws',
    'head_butt',
    'wild_oats',
    'leaf_dagger',
    'razor_fang',
    'claw_cyclone',
    'tail_blow',
    'blockhead',
    'brain_crush',
    'lamb_chop',
    'sheep_charge',
    'big_scissors',
    'needleshot',
    'random_needles',
    'frogkick',
    'power_attack_beetle',
    'rhino_attack',
    'mandibular_bite',
    'nimble_snap',
    'cyclotail',
    'double_claw',
    'grapple',
    'spinning_top'
);
