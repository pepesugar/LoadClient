BEGIN TRANSACTION;
CREATE TABLE IF NOT EXISTS "ATTEST_FORM" (
	"af_id"	INTEGER,
	"exam"	INTEGER DEFAULT 0,
	"midterm"	INTEGER DEFAULT 0,
	"dif_midterm"	INTEGER DEFAULT 0,
	"course_work"	INTEGER DEFAULT 0,
	"pract_work"	INTEGER DEFAULT 0,
	"af_name"	TEXT,
	PRIMARY KEY("af_id" AUTOINCREMENT)
);
CREATE TABLE IF NOT EXISTS "ATTEST_FORM_ITEM" (
	"afi_id"	INTEGER,
	"af_id"	INTEGER NOT NULL,
	"work_kind_id"	INTEGER NOT NULL,
	UNIQUE("af_id","work_kind_id"),
	PRIMARY KEY("afi_id" AUTOINCREMENT),
	FOREIGN KEY("af_id") REFERENCES "ATTEST_FORM"("af_id"),
	FOREIGN KEY("work_kind_id") REFERENCES "WORK_KIND"("work_kind_id")
);
CREATE TABLE IF NOT EXISTS "CONDITIONS" (
	"conditions_id"	INTEGER,
	"condition_name"	TEXT NOT NULL,
	PRIMARY KEY("conditions_id" AUTOINCREMENT)
);
CREATE TABLE IF NOT EXISTS "DEPARTMENT" (
	"department_id"	INTEGER,
	"institute"	TEXT,
	"name"	TEXT NOT NULL,
	PRIMARY KEY("department_id")
);
CREATE TABLE IF NOT EXISTS "DISCIPLINE" (
	"discipline_id"	INTEGER,
	"discipline_name"	TEXT NOT NULL,
	"attest_form"	INTEGER,
	"learning_plan"	INTEGER,
	"hours"	INTEGER,
	"course"	INTEGER,
	"semester"	INTEGER,
	"department_id"	INTEGER NOT NULL,
	PRIMARY KEY("discipline_id" AUTOINCREMENT),
	FOREIGN KEY("attest_form") REFERENCES "ATTEST_FORM"("af_id"),
	FOREIGN KEY("department_id") REFERENCES "DEPARTMENT"("department_id"),
	FOREIGN KEY("hours") REFERENCES "HOURS"("hours_id"),
	FOREIGN KEY("learning_plan") REFERENCES "LEARNING_PLAN"("lp_id")
);
CREATE TABLE IF NOT EXISTS "DISCIPLINE_CATALOG" (
	"discipline_id"	INTEGER,
	"discipline_name"	TEXT NOT NULL,
	"identity_key"	TEXT NOT NULL UNIQUE,
	PRIMARY KEY("discipline_id" AUTOINCREMENT)
);
CREATE TABLE IF NOT EXISTS "EDUCATION_LEVEL" (
	"el_id"	INTEGER,
	"el_name"	TEXT NOT NULL UNIQUE,
	PRIMARY KEY("el_id")
);
CREATE TABLE IF NOT EXISTS "FINANCING_SOURCES" (
	"financing_id"	INTEGER,
	"financing_name"	TEXT NOT NULL,
	"short_name"	TEXT NOT NULL,
	PRIMARY KEY("financing_id" AUTOINCREMENT)
);
CREATE TABLE IF NOT EXISTS "GROUP" (
	"group_id"	INTEGER,
	"name"	TEXT NOT NULL,
	"learning_plan_id"	INTEGER,
	"count"	INTEGER NOT NULL,
	PRIMARY KEY("group_id" AUTOINCREMENT),
	FOREIGN KEY("learning_plan_id") REFERENCES "LEARNING_PLAN"("lp_id")
);
CREATE TABLE IF NOT EXISTS "HOURS" (
	"hours_id"	INTEGER,
	"lectures"	REAL DEFAULT 0,
	"seminars"	REAL DEFAULT 0,
	"labs"	REAL DEFAULT 0,
	"tests"	REAL DEFAULT 0,
	"consult"	REAL DEFAULT 0,
	"exam"	REAL DEFAULT 0,
	"total"	REAL DEFAULT 0,
	"review"	REAL DEFAULT 0,
	"self_study"	REAL DEFAULT 0,
	"total_hours"	REAL DEFAULT 0,
	"individual_classes"	REAL NOT NULL DEFAULT 0,
	PRIMARY KEY("hours_id" AUTOINCREMENT)
);
CREATE TABLE IF NOT EXISTS "LEARNING_FORM" (
	"lf_id"	INTEGER,
	"lf_name"	TEXT NOT NULL UNIQUE,
	PRIMARY KEY("lf_id" AUTOINCREMENT)
);
CREATE TABLE IF NOT EXISTS "LEARNING_PLAN" (
	"lp_id"	INTEGER,
	"lp_year"	TEXT,
	"learning_form"	INTEGER,
	"specialisation"	INTEGER,
	"education_level"	INTEGER,
	"last_update"	TEXT,
	"filename"	TEXT,
	"content_hash"	TEXT,
	"logical_plan_id"	INTEGER,
	"version_no"	INTEGER DEFAULT 1,
	"is_current"	INTEGER NOT NULL DEFAULT 1,
	PRIMARY KEY("lp_id" AUTOINCREMENT),
	FOREIGN KEY("education_level") REFERENCES "EDUCATION_LEVEL"("el_id"),
	FOREIGN KEY("learning_form") REFERENCES "LEARNING_FORM"("lf_id"),
	FOREIGN KEY("specialisation") REFERENCES "SPECIALISATION"("specialisation_id")
);
CREATE TABLE IF NOT EXISTS "LECTURER" (
	"lecturer_id"	INTEGER,
	"user_id"	INTEGER NOT NULL,
	"power_id"	INTEGER,
	"post_id"	INTEGER,
	"title_id"	INTEGER,
	"stavka"	REAL,
	"conditions_id"	INTEGER,
	"department_id"	INTEGER,
	"employment_date"	TEXT,
	"unemployment_date"	TEXT,
	"financing_id"	INTEGER,
	PRIMARY KEY("lecturer_id" AUTOINCREMENT),
	FOREIGN KEY("conditions_id") REFERENCES "CONDITIONS"("conditions_id"),
	FOREIGN KEY("department_id") REFERENCES "DEPARTMENT"("department_id"),
	FOREIGN KEY("financing_id") REFERENCES "FINANCING_SOURCES"("financing_id"),
	FOREIGN KEY("post_id") REFERENCES "POSTS"("post_id"),
	FOREIGN KEY("power_id") REFERENCES "POWERS"("power_id"),
	FOREIGN KEY("title_id") REFERENCES "TITLES"("title_id"),
	FOREIGN KEY("user_id") REFERENCES "USER"("user_id")
);
CREATE TABLE IF NOT EXISTS "LESSON_TYPE" (
	"lesson_type_id"	INTEGER,
	"lesson_type_name"	TEXT NOT NULL UNIQUE,
	PRIMARY KEY("lesson_type_id" AUTOINCREMENT)
);
CREATE TABLE IF NOT EXISTS "LOAD_PART" (
	"part_id"	INTEGER,
	"discipline_id"	INTEGER NOT NULL,
	"group_id"	INTEGER NOT NULL,
	"hours_id"	INTEGER NOT NULL,
	PRIMARY KEY("part_id" AUTOINCREMENT),
	FOREIGN KEY("discipline_id") REFERENCES "DISCIPLINE"("discipline_id") ON DELETE CASCADE,
	FOREIGN KEY("group_id") REFERENCES "GROUP"("group_id") ON DELETE CASCADE,
	FOREIGN KEY("hours_id") REFERENCES "HOURS"("hours_id")
);
CREATE TABLE IF NOT EXISTS "LOAD" (
	"load_id"	INTEGER,
	"lecturer_id"	INTEGER NOT NULL,
	"group_id"	INTEGER NOT NULL,
	"discipline_id"	INTEGER NOT NULL,
	"is_duplicate"	INTEGER DEFAULT 0,
	"hours_id"	INTEGER,
	"work_type"	TEXT,
	"allocated_hours"	REAL,
	"part_id"	INTEGER,
	PRIMARY KEY("load_id" AUTOINCREMENT),
	FOREIGN KEY("discipline_id") REFERENCES "DISCIPLINE"("discipline_id"),
	FOREIGN KEY("group_id") REFERENCES "GROUP"("group_id"),
	FOREIGN KEY("hours_id") REFERENCES "HOURS"("hours_id"),
	FOREIGN KEY("lecturer_id") REFERENCES "LECTURER"("lecturer_id"),
	FOREIGN KEY("part_id") REFERENCES "LOAD_PART"("part_id") ON DELETE CASCADE
);
CREATE TABLE IF NOT EXISTS "LOAD_BUNDLE" (
	"bundle_id"	INTEGER,
	"is_expanded"	INTEGER NOT NULL DEFAULT 0,
	PRIMARY KEY("bundle_id" AUTOINCREMENT)
);
CREATE TABLE IF NOT EXISTS "LOAD_BUNDLE_ITEM" (
	"bundle_id"	INTEGER NOT NULL,
	"discipline_id"	INTEGER NOT NULL,
	"group_id"	INTEGER NOT NULL,
	"part_id"	INTEGER,
	PRIMARY KEY("bundle_id","discipline_id","group_id","part_id"),
	FOREIGN KEY("bundle_id") REFERENCES "LOAD_BUNDLE"("bundle_id") ON DELETE CASCADE,
	FOREIGN KEY("discipline_id") REFERENCES "DISCIPLINE"("discipline_id") ON DELETE CASCADE,
	FOREIGN KEY("group_id") REFERENCES "GROUP"("group_id") ON DELETE CASCADE,
	FOREIGN KEY("part_id") REFERENCES "LOAD_PART"("part_id") ON DELETE CASCADE
);
CREATE UNIQUE INDEX IF NOT EXISTS "uq_load_bundle_item_pair"
	ON "LOAD_BUNDLE_ITEM"("discipline_id","group_id") WHERE "part_id" IS NULL;
CREATE UNIQUE INDEX IF NOT EXISTS "uq_load_bundle_item_part"
	ON "LOAD_BUNDLE_ITEM"("discipline_id","group_id","part_id") WHERE "part_id" IS NOT NULL;
CREATE TABLE IF NOT EXISTS "LOAD_ASSIGNMENT" (
	"assignment_id"	INTEGER,
	"stream_id"	INTEGER NOT NULL,
	"discipline_id"	INTEGER NOT NULL,
	"lecturer_id"	INTEGER NOT NULL,
	"lesson_type_id"	INTEGER NOT NULL,
	"hours_id"	INTEGER NOT NULL,
	"share"	REAL NOT NULL CHECK("share" > 0 AND "share" <= 1),
	"allocated_hours"	REAL NOT NULL CHECK("allocated_hours" >= 0),
	PRIMARY KEY("assignment_id" AUTOINCREMENT),
	FOREIGN KEY("discipline_id") REFERENCES "DISCIPLINE_CATALOG"("discipline_id") ON DELETE RESTRICT,
	FOREIGN KEY("hours_id") REFERENCES "HOURS"("hours_id") ON DELETE RESTRICT,
	FOREIGN KEY("lecturer_id") REFERENCES "LECTURER"("lecturer_id") ON DELETE RESTRICT,
	FOREIGN KEY("lesson_type_id") REFERENCES "LESSON_TYPE"("lesson_type_id") ON DELETE RESTRICT,
	FOREIGN KEY("stream_id") REFERENCES "LOAD_STREAM"("stream_id") ON DELETE RESTRICT
);
CREATE TABLE IF NOT EXISTS "LOAD_ASSIGNMENT_GROUP" (
	"assignment_id"	INTEGER NOT NULL,
	"group_id"	INTEGER NOT NULL,
	"share"	REAL NOT NULL CHECK("share" > 0 AND "share" <= 1),
	"allocated_hours"	REAL NOT NULL CHECK("allocated_hours" >= 0),
	PRIMARY KEY("assignment_id","group_id"),
	FOREIGN KEY("assignment_id") REFERENCES "LOAD_ASSIGNMENT"("assignment_id") ON DELETE CASCADE,
	FOREIGN KEY("group_id") REFERENCES "GROUP"("group_id") ON DELETE RESTRICT
);
CREATE TABLE IF NOT EXISTS "LOAD_STREAM" (
	"stream_id"	INTEGER,
	"learning_plan_id"	INTEGER NOT NULL,
	"name"	TEXT,
	"lecturer_id"	INTEGER,
	"is_expanded"	INTEGER NOT NULL DEFAULT 0,
	PRIMARY KEY("stream_id" AUTOINCREMENT),
	FOREIGN KEY("learning_plan_id") REFERENCES "LEARNING_PLAN"("lp_id") ON DELETE RESTRICT
);
CREATE TABLE IF NOT EXISTS "LOAD_STREAM_DISCIPLINE" (
	"stream_id"	INTEGER NOT NULL,
	"discipline_id"	INTEGER NOT NULL,
	PRIMARY KEY("stream_id","discipline_id"),
	FOREIGN KEY("discipline_id") REFERENCES "DISCIPLINE"("discipline_id") ON DELETE RESTRICT,
	FOREIGN KEY("stream_id") REFERENCES "LOAD_STREAM"("stream_id") ON DELETE CASCADE
);
CREATE TABLE IF NOT EXISTS "LOAD_STREAM_GROUP" (
	"stream_id"	INTEGER NOT NULL,
	"group_id"	INTEGER NOT NULL,
	PRIMARY KEY("stream_id","group_id"),
	FOREIGN KEY("group_id") REFERENCES "GROUP"("group_id") ON DELETE RESTRICT,
	FOREIGN KEY("stream_id") REFERENCES "LOAD_STREAM"("stream_id") ON DELETE CASCADE
);
CREATE TABLE IF NOT EXISTS "PLAN_DISCIPLINE" (
	"plan_discipline_id"	INTEGER,
	"discipline_id"	INTEGER NOT NULL,
	"learning_plan_id"	INTEGER NOT NULL,
	"attest_form"	INTEGER NOT NULL,
	"hours"	INTEGER NOT NULL,
	"course"	INTEGER NOT NULL CHECK("course" BETWEEN 1 AND 6),
	"semester"	INTEGER NOT NULL CHECK("semester" BETWEEN 1 AND 12),
	"department_id"	INTEGER NOT NULL,
	UNIQUE("discipline_id","learning_plan_id","course","semester"),
	PRIMARY KEY("plan_discipline_id" AUTOINCREMENT),
	FOREIGN KEY("attest_form") REFERENCES "ATTEST_FORM"("af_id") ON DELETE RESTRICT,
	FOREIGN KEY("department_id") REFERENCES "DEPARTMENT"("department_id") ON DELETE RESTRICT,
	FOREIGN KEY("discipline_id") REFERENCES "DISCIPLINE_CATALOG"("discipline_id") ON DELETE RESTRICT,
	FOREIGN KEY("hours") REFERENCES "HOURS"("hours_id") ON DELETE RESTRICT,
	FOREIGN KEY("learning_plan_id") REFERENCES "LEARNING_PLAN"("lp_id") ON DELETE RESTRICT
);
CREATE TABLE IF NOT EXISTS "POSTS" (
	"post_id"	INTEGER,
	"post_name"	TEXT NOT NULL,
	"min_rate"	DECIMAL NOT NULL DEFAULT 0,
	"max_rate"	DECIMAL NOT NULL DEFAULT 0,
	PRIMARY KEY("post_id" AUTOINCREMENT)
);
CREATE TABLE IF NOT EXISTS "POWERS" (
	"power_id"	INTEGER,
	"power_name"	TEXT NOT NULL,
	PRIMARY KEY("power_id" AUTOINCREMENT)
);
CREATE TABLE IF NOT EXISTS "ROLE" (
	"role_id"	INTEGER,
	"name"	TEXT NOT NULL UNIQUE,
	"role_name"	TEXT,
	"student"	INTEGER DEFAULT 0,
	"lecturer"	INTEGER DEFAULT 0,
	"spec_main"	INTEGER DEFAULT 0,
	"depart_main"	INTEGER DEFAULT 0,
	"subdirector"	INTEGER DEFAULT 0,
	"director"	INTEGER DEFAULT 0,
	PRIMARY KEY("role_id" AUTOINCREMENT)
);
CREATE TABLE IF NOT EXISTS "SPECIALISATION" (
	"specialisation_id"	INTEGER,
	"code"	TEXT NOT NULL UNIQUE,
	"name"	TEXT NOT NULL,
	"level"	INTEGER,
	"standard_number"	TEXT,
	"standard_year"	TEXT,
	"short_name"	TEXT NOT NULL DEFAULT '',
	PRIMARY KEY("specialisation_id" AUTOINCREMENT)
);
CREATE TABLE IF NOT EXISTS "STUDENTS_BY_GROUP" (
	"id"	INTEGER,
	"group_id"	INTEGER NOT NULL,
	"course"	INTEGER NOT NULL,
	"number"	INTEGER NOT NULL,
	PRIMARY KEY("id" AUTOINCREMENT),
	FOREIGN KEY("group_id") REFERENCES "GROUP"("group_id")
);
CREATE TABLE IF NOT EXISTS "TITLES" (
	"title_id"	INTEGER,
	"title_name"	TEXT NOT NULL,
	PRIMARY KEY("title_id" AUTOINCREMENT)
);
CREATE TABLE IF NOT EXISTS "USER" (
	"user_id"	INTEGER,
	"role"	INTEGER,
	"name"	TEXT NOT NULL,
	"surname"	TEXT NOT NULL,
	"third_name"	TEXT,
	"email"	TEXT NOT NULL UNIQUE,
	"password"	TEXT NOT NULL,
	PRIMARY KEY("user_id" AUTOINCREMENT),
	FOREIGN KEY("role") REFERENCES "ROLE"("role_id")
);
CREATE TABLE IF NOT EXISTS "WORK_KIND" (
	"work_kind_id"	INTEGER,
	"work_kind_name"	TEXT NOT NULL UNIQUE,
	PRIMARY KEY("work_kind_id")
);
COMMIT;
