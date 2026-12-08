import argparse
import random
import re

from library_db import STUDENT_BORROW_LIMIT, add_db_arguments, open_database

FIRST_NAMES = [
    "Aaliyah", "Aaron", "Abigail", "Adam", "Aiden", "Alexander", "Alice", "Amara", "Amelia", "Andrew",
    "Anna", "Arjun", "Aria", "Ava", "Benjamin", "Brandon", "Brianna", "Caleb", "Camila", "Carlos",
    "Charlotte", "Chloe", "Christopher", "Daniel", "David", "Diego", "Dylan", "Elena", "Eli", "Elijah",
    "Ella", "Emily", "Emma", "Ethan", "Evelyn", "Fatima", "Gabriel", "Grace", "Hana", "Hannah",
    "Harper", "Henry", "Isaac", "Isabella", "Jack", "Jacob", "James", "Jasmine", "Jayden", "Jessica",
    "Joshua", "Julia", "Kai", "Kayla", "Leah", "Leo", "Liam", "Lily", "Logan", "Lucas",
    "Luna", "Madison", "Malik", "Maria", "Mason", "Mateo", "Maya", "Mia", "Michael", "Mohammed",
    "Naomi", "Nathan", "Noah", "Nora", "Oliver", "Olivia", "Omar", "Priya", "Rachel", "Riley",
    "Ryan", "Samuel", "Sara", "Sebastian", "Sofia", "Sophia", "Taylor", "Thomas", "Tyler", "Valentina",
    "Victoria", "Wei", "William", "Wyatt", "Xavier", "Yara", "Yusuf", "Zachary", "Zara", "Zoe",
]

LAST_NAMES = [
    "Adams", "Ahmed", "Ali", "Allen", "Anderson", "Bailey", "Baker", "Bennett", "Brooks", "Brown",
    "Campbell", "Carter", "Chen", "Clark", "Collins", "Cook", "Cooper", "Cruz", "Davis", "Diaz",
    "Edwards", "Evans", "Fischer", "Flores", "Garcia", "Gomez", "Gonzalez", "Gray", "Green", "Gupta",
    "Hall", "Harris", "Hernandez", "Hill", "Hughes", "Jackson", "James", "Johnson", "Jones", "Kelly",
    "Khan", "Kim", "King", "Kowalski", "Lee", "Lewis", "Lopez", "Martin", "Martinez", "Mendoza",
    "Miller", "Mitchell", "Moore", "Morgan", "Morris", "Murphy", "Nakamura", "Nelson", "Nguyen", "O'Brien",
    "Okafor", "Ortiz", "Parker", "Patel", "Perez", "Peterson", "Phillips", "Ramirez", "Reed", "Reyes",
    "Richardson", "Rivera", "Roberts", "Robinson", "Rodriguez", "Rogers", "Ross", "Sanchez", "Santos", "Schmidt",
    "Scott", "Shah", "Silva", "Singh", "Smith", "Stewart", "Sullivan", "Taylor", "Thomas", "Thompson",
    "Torres", "Turner", "Walker", "Wang", "Ward", "Watson", "White", "Williams", "Wilson", "Wright",
]


def email_part(text):
    return re.sub(r"[^a-z0-9]", "", text.lower())


def make_students(count, first_id, domain, rng):
    students = []
    for offset in range(count):
        patron_id = first_id + offset
        first = rng.choice(FIRST_NAMES)
        last = rng.choice(LAST_NAMES)
        email = "{}.{}{}@{}".format(email_part(first), email_part(last), patron_id, domain)
        students.append((patron_id, "{} {}".format(first, last), email, "student", STUDENT_BORROW_LIMIT, 0.0))
    return students


def positive_int(text):
    value = int(text)
    if value < 1:
        raise argparse.ArgumentTypeError("must be at least 1")
    return value


def main():
    parser = argparse.ArgumentParser(
        description="Add randomly generated student patrons to the library database.",
    )
    parser.add_argument("count", type=positive_int, help="number of students to add")
    add_db_arguments(parser)
    parser.add_argument(
        "--domain",
        default="students.example.edu",
        help="email domain for the generated students (default: students.example.edu)",
    )
    parser.add_argument("--seed", type=int, help="random seed, to generate the same students again")
    args = parser.parse_args()

    connection = open_database(args.db, args.create)
    with connection:
        next_id = connection.execute("SELECT COALESCE(MAX(patron_id), 0) + 1 FROM patrons").fetchone()[0]
        students = make_students(args.count, next_id, args.domain, random.Random(args.seed))
        connection.executemany(
            "INSERT INTO patrons (patron_id, name, email, patron_type, borrow_limit, fines_owed) "
            "VALUES (?, ?, ?, ?, ?, ?)",
            students,
        )
    total = connection.execute("SELECT COUNT(*) FROM patrons").fetchone()[0]
    connection.close()

    print("Added {} students (IDs {}-{}) to {}. The database now has {} patrons.".format(
        len(students), students[0][0], students[-1][0], args.db, total))


if __name__ == "__main__":
    main()
