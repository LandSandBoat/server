-- Changes Tonosama Rice Ball's NQ yield from 2 to 4.
-- Source: https://forum.square-enix.com/ffxi/threads/22099-March-27-2012-%28JST%29-Version-Update
UPDATE `synth_recipes` SET `ResultQty` = 2 WHERE `ID` = 74523;

-- Changes Automaton Oil synthesis yields back to Automaton Oil x3 (NQ), +1 x3 (HQ1/HQ2), +2 x3 (HQ3).
-- Source: https://wiki.ffo.jp/html/3762.html
UPDATE `synth_recipes` SET `ResultHQ2` = 18732, `ResultHQ3` = 18733, `ResultQty` = 3, `ResultHQ1Qty` = 3, `ResultHQ2Qty` = 3, `ResultHQ3Qty` = 3 WHERE `ID` = 61025;
