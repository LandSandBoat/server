import mariadb


def migration_name():
    return "Drop recipeid from audit_craft"


def check_preconditions(cur):
    return


def needs_to_run(cur):
    cur.execute("SHOW COLUMNS FROM audit_craft LIKE 'recipeid';")
    return cur.fetchone() is not None


def migrate(cur, db):
    try:
        cur.execute("ALTER TABLE audit_craft DROP COLUMN recipeid;")
        db.commit()
    except mariadb.Error as err:
        print("Something went wrong: {}".format(err))
