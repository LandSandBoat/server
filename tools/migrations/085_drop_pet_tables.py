import mariadb

TABLES = [
    "automaton_abilities",
    "automaton_spells",
    "pet_list",
    "pet_name",
    "pet_skills",
]


def migration_name():
    return "Drop legacy pet and automaton tables"


def check_preconditions(cur):
    return


def needs_to_run(cur):
    for table in TABLES:
        cur.execute("SHOW TABLES LIKE '{}'".format(table))
        if cur.fetchone():
            return True
    return False


def migrate(cur, db):
    try:
        for table in TABLES:
            cur.execute("DROP TABLE IF EXISTS `{}`;".format(table))
        db.commit()
    except mariadb.Error as err:
        print("Something went wrong: {}".format(err))
