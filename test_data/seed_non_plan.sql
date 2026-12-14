-- ============================================================================
-- seed_non_plan.sql — тестовые данные, НЕ связанные с учебным планом (PLX).
--
-- Что парсер учебного плана (plx-parser) заполняет сам и что поэтому здесь
-- ОТСУТСТВУЕТ: SPECIALISATION, LEARNING_FORM, EDUCATION_LEVEL, LEARNING_PLAN,
-- DEPARTMENT, DISCIPLINE, DISCIPLINE_CATALOG, PLAN_DISCIPLINE, ATTEST_FORM,
-- ATTEST_FORM_ITEM, WORK_KIND, HOURS.
--
-- Что заполняется здесь:
--   USER   (30)  — физические лица (преподаватели), SHA-256 хэши паролей;
--   LECTURER (30) — кадровые данные преподавателей (department_id = NULL,
--                  т.к. кафедры приходят из учебного плана);
--   ROLE, POSTS, POWERS, TITLES, CONDITIONS, FINANCING_SOURCES — справочники,
--                  по реалистичному количеству записей.
--
-- Скрипт идемпотентен: повторный запуск не создаёт дубликатов.
-- Роли «Администратор» и «Пользователь» создаёт само приложение
-- (db_connector.cpp), здесь они намеренно не дублируются.
--
-- Пароли (открытый текст) перечислены в README.md рядом с этим файлом.
-- Хэш считается как SHA-256 hex от UTF-8 строки (см. mainwindow.cpp:225).
-- ============================================================================

BEGIN TRANSACTION;

-- ----------------------------------------------------------------------------
-- ROLE (справочник ролей; флаги: student/lecturer/spec_main/depart_main/
-- subdirector/director)
-- ----------------------------------------------------------------------------
INSERT INTO ROLE (name, role_name, student, lecturer, spec_main, depart_main, subdirector, director)
SELECT 'Преподаватель', 'Преподаватель', 0, 1, 0, 0, 0, 0
WHERE NOT EXISTS (SELECT 1 FROM ROLE WHERE name = 'Преподаватель');

INSERT INTO ROLE (name, role_name, student, lecturer, spec_main, depart_main, subdirector, director)
SELECT 'Студент', 'Студент', 1, 0, 0, 0, 0, 0
WHERE NOT EXISTS (SELECT 1 FROM ROLE WHERE name = 'Студент');

INSERT INTO ROLE (name, role_name, student, lecturer, spec_main, depart_main, subdirector, director)
SELECT 'Специалист УО', 'Специалист учебного отдела', 0, 0, 1, 0, 0, 0
WHERE NOT EXISTS (SELECT 1 FROM ROLE WHERE name = 'Специалист УО');

INSERT INTO ROLE (name, role_name, student, lecturer, spec_main, depart_main, subdirector, director)
SELECT 'Заведующий кафедрой', 'Заведующий кафедрой', 0, 1, 0, 1, 0, 0
WHERE NOT EXISTS (SELECT 1 FROM ROLE WHERE name = 'Заведующий кафедрой');

INSERT INTO ROLE (name, role_name, student, lecturer, spec_main, depart_main, subdirector, director)
SELECT 'Заместитель директора', 'Заместитель директора', 0, 0, 0, 0, 1, 0
WHERE NOT EXISTS (SELECT 1 FROM ROLE WHERE name = 'Заместитель директора');

INSERT INTO ROLE (name, role_name, student, lecturer, spec_main, depart_main, subdirector, director)
SELECT 'Директор', 'Директор', 0, 0, 0, 0, 0, 1
WHERE NOT EXISTS (SELECT 1 FROM ROLE WHERE name = 'Директор');

-- ----------------------------------------------------------------------------
-- POSTS (должности: наименование, мин./макс. ставка)
-- ----------------------------------------------------------------------------
INSERT INTO POSTS (post_name, min_rate, max_rate)
SELECT 'Директор', 1.0, 1.0
WHERE NOT EXISTS (SELECT 1 FROM POSTS WHERE post_name = 'Директор');

INSERT INTO POSTS (post_name, min_rate, max_rate)
SELECT 'Заместитель директора', 1.0, 1.0
WHERE NOT EXISTS (SELECT 1 FROM POSTS WHERE post_name = 'Заместитель директора');

INSERT INTO POSTS (post_name, min_rate, max_rate)
SELECT 'Декан', 1.0, 1.0
WHERE NOT EXISTS (SELECT 1 FROM POSTS WHERE post_name = 'Декан');

INSERT INTO POSTS (post_name, min_rate, max_rate)
SELECT 'Заместитель декана', 0.5, 1.0
WHERE NOT EXISTS (SELECT 1 FROM POSTS WHERE post_name = 'Заместитель декана');

INSERT INTO POSTS (post_name, min_rate, max_rate)
SELECT 'Заведующий кафедрой', 1.0, 1.5
WHERE NOT EXISTS (SELECT 1 FROM POSTS WHERE post_name = 'Заведующий кафедрой');

INSERT INTO POSTS (post_name, min_rate, max_rate)
SELECT 'Профессор', 0.25, 1.0
WHERE NOT EXISTS (SELECT 1 FROM POSTS WHERE post_name = 'Профессор');

INSERT INTO POSTS (post_name, min_rate, max_rate)
SELECT 'Доцент', 0.25, 1.25
WHERE NOT EXISTS (SELECT 1 FROM POSTS WHERE post_name = 'Доцент');

INSERT INTO POSTS (post_name, min_rate, max_rate)
SELECT 'Старший преподаватель', 0.25, 1.0
WHERE NOT EXISTS (SELECT 1 FROM POSTS WHERE post_name = 'Старший преподаватель');

INSERT INTO POSTS (post_name, min_rate, max_rate)
SELECT 'Преподаватель', 0.25, 1.5
WHERE NOT EXISTS (SELECT 1 FROM POSTS WHERE post_name = 'Преподаватель');

INSERT INTO POSTS (post_name, min_rate, max_rate)
SELECT 'Ассистент', 0.25, 1.0
WHERE NOT EXISTS (SELECT 1 FROM POSTS WHERE post_name = 'Ассистент');

INSERT INTO POSTS (post_name, min_rate, max_rate)
SELECT 'Заведующий лабораторией', 0.5, 1.0
WHERE NOT EXISTS (SELECT 1 FROM POSTS WHERE post_name = 'Заведующий лабораторией');

INSERT INTO POSTS (post_name, min_rate, max_rate)
SELECT 'Инженер учебно-вспомогательного персонала', 0.25, 1.0
WHERE NOT EXISTS (SELECT 1 FROM POSTS WHERE post_name = 'Инженер учебно-вспомогательного персонала');

-- ----------------------------------------------------------------------------
-- POWERS (учебные полномочия преподавателя)
-- ----------------------------------------------------------------------------
INSERT INTO POWERS (power_name)
SELECT 'Чтение лекций'
WHERE NOT EXISTS (SELECT 1 FROM POWERS WHERE power_name = 'Чтение лекций');

INSERT INTO POWERS (power_name)
SELECT 'Проведение практических занятий'
WHERE NOT EXISTS (SELECT 1 FROM POWERS WHERE power_name = 'Проведение практических занятий');

INSERT INTO POWERS (power_name)
SELECT 'Проведение лабораторных занятий'
WHERE NOT EXISTS (SELECT 1 FROM POWERS WHERE power_name = 'Проведение лабораторных занятий');

INSERT INTO POWERS (power_name)
SELECT 'Проведение семинарских занятий'
WHERE NOT EXISTS (SELECT 1 FROM POWERS WHERE power_name = 'Проведение семинарских занятий');

INSERT INTO POWERS (power_name)
SELECT 'Приём экзаменов и зачётов'
WHERE NOT EXISTS (SELECT 1 FROM POWERS WHERE power_name = 'Приём экзаменов и зачётов');

INSERT INTO POWERS (power_name)
SELECT 'Руководство курсовыми и дипломными работами'
WHERE NOT EXISTS (SELECT 1 FROM POWERS WHERE power_name = 'Руководство курсовыми и дипломными работами');

INSERT INTO POWERS (power_name)
SELECT 'Руководство практикой студентов'
WHERE NOT EXISTS (SELECT 1 FROM POWERS WHERE power_name = 'Руководство практикой студентов');

INSERT INTO POWERS (power_name)
SELECT 'Разработка учебно-методических материалов'
WHERE NOT EXISTS (SELECT 1 FROM POWERS WHERE power_name = 'Разработка учебно-методических материалов');

INSERT INTO POWERS (power_name)
SELECT 'Проверка контрольных и самостоятельных работ'
WHERE NOT EXISTS (SELECT 1 FROM POWERS WHERE power_name = 'Проверка контрольных и самостоятельных работ');

INSERT INTO POWERS (power_name)
SELECT 'Консультирование студентов'
WHERE NOT EXISTS (SELECT 1 FROM POWERS WHERE power_name = 'Консультирование студентов');

-- ----------------------------------------------------------------------------
-- TITLES (учёные степени и звания)
-- ----------------------------------------------------------------------------
INSERT INTO TITLES (title_name)
SELECT 'Доктор технических наук'
WHERE NOT EXISTS (SELECT 1 FROM TITLES WHERE title_name = 'Доктор технических наук');

INSERT INTO TITLES (title_name)
SELECT 'Кандидат технических наук'
WHERE NOT EXISTS (SELECT 1 FROM TITLES WHERE title_name = 'Кандидат технических наук');

INSERT INTO TITLES (title_name)
SELECT 'Доктор физико-математических наук'
WHERE NOT EXISTS (SELECT 1 FROM TITLES WHERE title_name = 'Доктор физико-математических наук');

INSERT INTO TITLES (title_name)
SELECT 'Кандидат физико-математических наук'
WHERE NOT EXISTS (SELECT 1 FROM TITLES WHERE title_name = 'Кандидат физико-математических наук');

INSERT INTO TITLES (title_name)
SELECT 'Доктор педагогических наук'
WHERE NOT EXISTS (SELECT 1 FROM TITLES WHERE title_name = 'Доктор педагогических наук');

INSERT INTO TITLES (title_name)
SELECT 'Кандидат педагогических наук'
WHERE NOT EXISTS (SELECT 1 FROM TITLES WHERE title_name = 'Кандидат педагогических наук');

INSERT INTO TITLES (title_name)
SELECT 'Профессор'
WHERE NOT EXISTS (SELECT 1 FROM TITLES WHERE title_name = 'Профессор');

INSERT INTO TITLES (title_name)
SELECT 'Доцент'
WHERE NOT EXISTS (SELECT 1 FROM TITLES WHERE title_name = 'Доцент');

INSERT INTO TITLES (title_name)
SELECT 'Старший научный сотрудник'
WHERE NOT EXISTS (SELECT 1 FROM TITLES WHERE title_name = 'Старший научный сотрудник');

INSERT INTO TITLES (title_name)
SELECT 'Заслуженный работник высшей школы РФ'
WHERE NOT EXISTS (SELECT 1 FROM TITLES WHERE title_name = 'Заслуженный работник высшей школы РФ');

-- ----------------------------------------------------------------------------
-- CONDITIONS (условия работы)
-- ----------------------------------------------------------------------------
INSERT INTO CONDITIONS (condition_name)
SELECT 'Основное место работы'
WHERE NOT EXISTS (SELECT 1 FROM CONDITIONS WHERE condition_name = 'Основное место работы');

INSERT INTO CONDITIONS (condition_name)
SELECT 'Внутреннее совместительство'
WHERE NOT EXISTS (SELECT 1 FROM CONDITIONS WHERE condition_name = 'Внутреннее совместительство');

INSERT INTO CONDITIONS (condition_name)
SELECT 'Внешнее совместительство'
WHERE NOT EXISTS (SELECT 1 FROM CONDITIONS WHERE condition_name = 'Внешнее совместительство');

INSERT INTO CONDITIONS (condition_name)
SELECT 'Почасовая оплата труда'
WHERE NOT EXISTS (SELECT 1 FROM CONDITIONS WHERE condition_name = 'Почасовая оплата труда');

INSERT INTO CONDITIONS (condition_name)
SELECT 'Срочный трудовой договор'
WHERE NOT EXISTS (SELECT 1 FROM CONDITIONS WHERE condition_name = 'Срочный трудовой договор');

INSERT INTO CONDITIONS (condition_name)
SELECT 'Договор ГПХ'
WHERE NOT EXISTS (SELECT 1 FROM CONDITIONS WHERE condition_name = 'Договор ГПХ');

INSERT INTO CONDITIONS (condition_name)
SELECT 'Замещение временно отсутствующего работника'
WHERE NOT EXISTS (SELECT 1 FROM CONDITIONS WHERE condition_name = 'Замещение временно отсутствующего работника');

INSERT INTO CONDITIONS (condition_name)
SELECT 'Неполный рабочий день'
WHERE NOT EXISTS (SELECT 1 FROM CONDITIONS WHERE condition_name = 'Неполный рабочий день');

-- ----------------------------------------------------------------------------
-- FINANCING_SOURCES (источники финансирования)
-- ----------------------------------------------------------------------------
INSERT INTO FINANCING_SOURCES (financing_name, short_name)
SELECT 'Бюджетное финансирование', 'бюджет'
WHERE NOT EXISTS (SELECT 1 FROM FINANCING_SOURCES WHERE financing_name = 'Бюджетное финансирование');

INSERT INTO FINANCING_SOURCES (financing_name, short_name)
SELECT 'Внебюджетное финансирование', 'внебюджет'
WHERE NOT EXISTS (SELECT 1 FROM FINANCING_SOURCES WHERE financing_name = 'Внебюджетное финансирование');

INSERT INTO FINANCING_SOURCES (financing_name, short_name)
SELECT 'Целевое финансирование', 'целевое'
WHERE NOT EXISTS (SELECT 1 FROM FINANCING_SOURCES WHERE financing_name = 'Целевое финансирование');

INSERT INTO FINANCING_SOURCES (financing_name, short_name)
SELECT 'Средства от приносящей доход деятельности', 'платные услуги'
WHERE NOT EXISTS (SELECT 1 FROM FINANCING_SOURCES WHERE financing_name = 'Средства от приносящей доход деятельности');

INSERT INTO FINANCING_SOURCES (financing_name, short_name)
SELECT 'Грантовое финансирование', 'грант'
WHERE NOT EXISTS (SELECT 1 FROM FINANCING_SOURCES WHERE financing_name = 'Грантовое финансирование');

-- ----------------------------------------------------------------------------
-- USER (30 преподавателей). Пароль — SHA-256 hex от открытого пароля
-- вида «ТранслитФамилии2026!» (см. README.md).
-- ----------------------------------------------------------------------------
INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Пётр', 'Иванов', 'Сергеевич', 'p.ivanov@uni.example.edu',
       '70c6c1bba29783d9a81cfda3872caf5080e69405a7d866caf9fda1720ad7e9c1'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 'p.ivanov@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Елена', 'Смирнова', 'Викторовна', 'e.smirnova@uni.example.edu',
       '89a74cf86c5575488bd7cd7927449ae103e19fdbdb45f74d25b7e3584f145538'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 'e.smirnova@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Андрей', 'Кузнецов', 'Николаевич', 'a.kuznetsov@uni.example.edu',
       '6c289b75c9c1c2cfb29a18ddd9a36b1262c2b00489f6b462a4ce8426e1f1648a'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 'a.kuznetsov@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Мария', 'Попова', 'Александровна', 'm.popova@uni.example.edu',
       '72fe6a1f9078695e0cfb394714e9110648d37033f613853b4bcc10b1d7739a7a'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 'm.popova@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Дмитрий', 'Васильев', 'Олегович', 'd.vasiliev@uni.example.edu',
       '95f9cffb2194e817dbe9ad692af561d8240da2647387185d5ccb96aa8b15dee6'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 'd.vasiliev@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Анна', 'Соколова', 'Игоревна', 'a.sokolova@uni.example.edu',
       '53953f4995f93258682f2413bfdd4706a829145e930c15cca13c8063be4da844'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 'a.sokolova@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Сергей', 'Михайлов', 'Петрович', 's.mihailov@uni.example.edu',
       'a2f27e7716811b67ab0fb969c6754ed9b7f56ddff7355d244ab92a70bb16c263'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 's.mihailov@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Ольга', 'Новикова', 'Дмитриевна', 'o.novikova@uni.example.edu',
       '1aa399842b4e93fdfbdbbe5e940cc4caaefd57e6df9ca2ed33aaf02ff75836b1'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 'o.novikova@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Алексей', 'Фёдоров', 'Владимирович', 'a.fedorov@uni.example.edu',
       'c14efdce9d3342046bcaf25cfddf73caf2c535234f912827ff8102dc2d210e27'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 'a.fedorov@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Татьяна', 'Морозова', 'Николаевна', 't.morozova@uni.example.edu',
       'd7a01acfc9959bf11199bf0c990a3100fab72ce3b673226ab768878ec5c24a83'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 't.morozova@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Игорь', 'Волков', 'Анатольевич', 'i.volkov@uni.example.edu',
       'd6e575264b3655d48301affc319af6374b45687ecbc15c6c09d5f336f47b3fdc'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 'i.volkov@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Светлана', 'Петрова', 'Юрьевна', 's.petrova@uni.example.edu',
       '27cc3e4046b7c15655b05dc52e9aa79cde39339f5e988e01921a9b7ea4b71b01'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 's.petrova@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Павел', 'Лебедев', 'Андреевич', 'p.lebedev@uni.example.edu',
       '0b65fc0a656440edd38b54a49596e6cf78f1c5d380a700088dbab35194166660'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 'p.lebedev@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Наталья', 'Орлова', 'Валерьевна', 'n.orlova@uni.example.edu',
       '1e04d4b8b804e0d02f245131bd4929a8682cd6cd228d6fa7fcf4ee4467e445e1'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 'n.orlova@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Роман', 'Козлов', 'Викторович', 'r.kozlov@uni.example.edu',
       'c9b267b08a91a3f719cab9da213d3b6ef9c6edaee9fad398130cbf2b06b8b2e4'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 'r.kozlov@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Ирина', 'Егорова', 'Михайловна', 'i.egorova@uni.example.edu',
       'e79122f8045851e809ff69f0015068613c77d3dade6b4078f2649b3f450d6b55'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 'i.egorova@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Никита', 'Павлов', 'Евгеньевич', 'n.pavlov@uni.example.edu',
       '3aa0476abf42c389691e3a069122e5986d03619cbfb7ca1ee2babe1f1b1a64cc'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 'n.pavlov@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Галина', 'Сидорова', 'Петровна', 'g.sidorova@uni.example.edu',
       'de350e8df2f63507c57afa2050f153ca08d1d72a5b26d5bd876e31455ff7fecf'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 'g.sidorova@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Артём', 'Семёнов', 'Сергеевич', 'a.semenov@uni.example.edu',
       'd0c474b6e63338f37789fecf745f44a4e179e63e00e39cc0c704421c2f812444'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 'a.semenov@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Дарья', 'Голубева', 'Андреевна', 'd.golubeva@uni.example.edu',
       'df82995eae35bcfded7da6ab1c766a4a733a8a892cb539130482313449cfab68'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 'd.golubeva@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Максим', 'Виноградов', 'Игоревич', 'm.vinogradov@uni.example.edu',
       '766570eecc03cae0d8891de8f7a44f067fd467e8fc10a46a0a17b53bf1161c30'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 'm.vinogradov@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Ксения', 'Богданова', 'Олеговна', 'k.bogdanova@uni.example.edu',
       '0ed72557a09e1796779c630c21eda061162c1929c648cac67c7cd4b914a75a02'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 'k.bogdanova@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Денис', 'Воробьёв', 'Александрович', 'd.vorobyov@uni.example.edu',
       '89f8a9ceba783bbfb770f9529b6d8d67f9e365e426222f9acf73a3c2c4a42b9e'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 'd.vorobyov@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Полина', 'Зайцева', 'Викторовна', 'p.zaytseva@uni.example.edu',
       '55087661f727a2058400a2fedc799f073de8f0888fe8b086c465b7ec8530235f'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 'p.zaytseva@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Екатерина', 'Павлова', 'Сергеевна', 'e.pavlova@uni.example.edu',
       'b1da79fa7ce7b22f0c31b9e9d8a314dee6812bd1d8794267ab3ef2124441b02c'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 'e.pavlova@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Глеб', 'Николаев', 'Романович', 'g.nikolaev@uni.example.edu',
       '546de400b38fcc89814117d476cea435a64e4b26541afd11ded5d37a9d717d6a'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 'g.nikolaev@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Алёна', 'Кузьмина', 'Дмитриевна', 'a.kuzmina@uni.example.edu',
       'b27bbc41748b42575169e70e6044c5062df5011053616b20512d292ae2736fe3'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 'a.kuzmina@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Кирилл', 'Соловьёв', 'Владиславович', 'k.solovyov@uni.example.edu',
       '8b673e645010e15e7a1976159474a252a2d22dc28eaf9ef3733f0f8f5f6ce410'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 'k.solovyov@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Людмила', 'Васильева', 'Борисовна', 'l.vasilyeva@uni.example.edu',
       '7764d0fa2e9fcc700525fe7d15dcedf4e36673af97e119c2c58b98e65d9dcda5'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 'l.vasilyeva@uni.example.edu');

INSERT INTO USER (role, name, surname, third_name, email, password)
SELECT (SELECT role_id FROM ROLE WHERE name = 'Преподаватель'),
       'Владислав', 'Романов', 'Игоревич', 'v.romanov@uni.example.edu',
       'aeadda4006c5001482049ae7976f3fe1837d6d03e129357667aa01fb8b57d4c8'
WHERE NOT EXISTS (SELECT 1 FROM USER WHERE email = 'v.romanov@uni.example.edu');

-- ----------------------------------------------------------------------------
-- LECTURER (30 кадровых записей, по одной на каждого пользователя).
-- department_id = NULL: кафедры берутся из учебных планов, а не из тестовых
-- данных (LEFT JOIN в lecturerdictionary.cpp это допускает).
-- ----------------------------------------------------------------------------
INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Чтение лекций'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Профессор'),
       (SELECT title_id FROM TITLES WHERE title_name = 'Доктор технических наук'),
       1.0,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Основное место работы'),
       NULL,
       '01.09.2008',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'бюджет')
FROM USER u
WHERE u.email = 'p.ivanov@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Проведение практических занятий'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Доцент'),
       (SELECT title_id FROM TITLES WHERE title_name = 'Кандидат технических наук'),
       1.0,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Основное место работы'),
       NULL,
       '01.09.2010',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'бюджет')
FROM USER u
WHERE u.email = 'e.smirnova@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Чтение лекций'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Доцент'),
       (SELECT title_id FROM TITLES WHERE title_name = 'Доцент'),
       0.75,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Основное место работы'),
       NULL,
       '10.09.2012',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'бюджет')
FROM USER u
WHERE u.email = 'a.kuznetsov@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Проведение семинарских занятий'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Старший преподаватель'),
       (SELECT title_id FROM TITLES WHERE title_name = 'Кандидат педагогических наук'),
       1.0,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Основное место работы'),
       NULL,
       '15.08.2014',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'бюджет')
FROM USER u
WHERE u.email = 'm.popova@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Проведение лабораторных занятий'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Преподаватель'),
       NULL,
       0.5,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Основное место работы'),
       NULL,
       '01.09.2016',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'бюджет')
FROM USER u
WHERE u.email = 'd.vasiliev@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Проверка контрольных и самостоятельных работ'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Преподаватель'),
       (SELECT title_id FROM TITLES WHERE title_name = 'Кандидат технических наук'),
       0.75,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Внутреннее совместительство'),
       NULL,
       '01.09.2017',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'внебюджет')
FROM USER u
WHERE u.email = 'a.sokolova@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Чтение лекций'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Доцент'),
       (SELECT title_id FROM TITLES WHERE title_name = 'Кандидат физико-математических наук'),
       1.0,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Основное место работы'),
       NULL,
       '05.09.2011',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'бюджет')
FROM USER u
WHERE u.email = 's.mihailov@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Проведение практических занятий'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Старший преподаватель'),
       NULL,
       0.75,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Основное место работы'),
       NULL,
       '20.08.2015',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'бюджет')
FROM USER u
WHERE u.email = 'o.novikova@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Чтение лекций'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Профессор'),
       (SELECT title_id FROM TITLES WHERE title_name = 'Доктор физико-математических наук'),
       1.0,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Основное место работы'),
       NULL,
       '01.09.2005',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'бюджет')
FROM USER u
WHERE u.email = 'a.fedorov@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Руководство курсовыми и дипломными работами'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Доцент'),
       (SELECT title_id FROM TITLES WHERE title_name = 'Кандидат педагогических наук'),
       1.0,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Основное место работы'),
       NULL,
       '01.09.2013',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'бюджет')
FROM USER u
WHERE u.email = 't.morozova@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Консультирование студентов'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Преподаватель'),
       NULL,
       0.25,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Почасовая оплата труда'),
       NULL,
       '01.02.2021',
       '30.06.2024',
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'бюджет')
FROM USER u
WHERE u.email = 'i.volkov@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Проведение семинарских занятий'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Старший преподаватель'),
       (SELECT title_id FROM TITLES WHERE title_name = 'Доцент'),
       1.0,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Основное место работы'),
       NULL,
       '12.08.2013',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'бюджет')
FROM USER u
WHERE u.email = 's.petrova@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Руководство практикой студентов'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Доцент'),
       (SELECT title_id FROM TITLES WHERE title_name = 'Кандидат технических наук'),
       0.75,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Внешнее совместительство'),
       NULL,
       '01.09.2019',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'внебюджет')
FROM USER u
WHERE u.email = 'p.lebedev@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Проведение лабораторных занятий'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Преподаватель'),
       NULL,
       0.5,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Основное место работы'),
       NULL,
       '01.09.2018',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'бюджет')
FROM USER u
WHERE u.email = 'n.orlova@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Проверка контрольных и самостоятельных работ'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Ассистент'),
       NULL,
       0.25,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Срочный трудовой договор'),
       NULL,
       '01.09.2024',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'бюджет')
FROM USER u
WHERE u.email = 'r.kozlov@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Разработка учебно-методических материалов'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Старший преподаватель'),
       (SELECT title_id FROM TITLES WHERE title_name = 'Кандидат технических наук'),
       1.0,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Основное место работы'),
       NULL,
       '03.09.2012',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'бюджет')
FROM USER u
WHERE u.email = 'i.egorova@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Проведение практических занятий'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Преподаватель'),
       NULL,
       0.5,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Основное место работы'),
       NULL,
       '01.09.2020',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'бюджет')
FROM USER u
WHERE u.email = 'n.pavlov@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Руководство курсовыми и дипломными работами'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Доцент'),
       (SELECT title_id FROM TITLES WHERE title_name = 'Доцент'),
       1.0,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Основное место работы'),
       NULL,
       '08.09.2009',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'бюджет')
FROM USER u
WHERE u.email = 'g.sidorova@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Чтение лекций'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Доцент'),
       (SELECT title_id FROM TITLES WHERE title_name = 'Кандидат физико-математических наук'),
       1.25,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Внутреннее совместительство'),
       NULL,
       '01.09.2016',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'целевое')
FROM USER u
WHERE u.email = 'a.semenov@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Консультирование студентов'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Преподаватель'),
       NULL,
       0.75,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Основное место работы'),
       NULL,
       '01.09.2021',
       '30.06.2023',
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'бюджет')
FROM USER u
WHERE u.email = 'd.golubeva@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Разработка учебно-методических материалов'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Старший преподаватель'),
       NULL,
       0.75,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Основное место работы'),
       NULL,
       '16.08.2017',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'бюджет')
FROM USER u
WHERE u.email = 'm.vinogradov@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Проведение семинарских занятий'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Доцент'),
       (SELECT title_id FROM TITLES WHERE title_name = 'Кандидат педагогических наук'),
       1.0,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Основное место работы'),
       NULL,
       '01.09.2014',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'бюджет')
FROM USER u
WHERE u.email = 'k.bogdanova@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Проведение лабораторных занятий'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Преподаватель'),
       NULL,
       0.5,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Основное место работы'),
       NULL,
       '01.09.2022',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'бюджет')
FROM USER u
WHERE u.email = 'd.vorobyov@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Проверка контрольных и самостоятельных работ'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Ассистент'),
       NULL,
       0.25,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Основное место работы'),
       NULL,
       '01.09.2025',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'бюджет')
FROM USER u
WHERE u.email = 'p.zaytseva@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Руководство практикой студентов'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Старший преподаватель'),
       (SELECT title_id FROM TITLES WHERE title_name = 'Доцент'),
       1.0,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Основное место работы'),
       NULL,
       '06.09.2011',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'бюджет')
FROM USER u
WHERE u.email = 'e.pavlova@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Чтение лекций'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Преподаватель'),
       (SELECT title_id FROM TITLES WHERE title_name = 'Кандидат технических наук'),
       0.75,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Основное место работы'),
       NULL,
       '01.09.2019',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'бюджет')
FROM USER u
WHERE u.email = 'g.nikolaev@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Проведение практических занятий'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Доцент'),
       (SELECT title_id FROM TITLES WHERE title_name = 'Кандидат технических наук'),
       1.0,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Основное место работы'),
       NULL,
       '01.09.2015',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'бюджет')
FROM USER u
WHERE u.email = 'a.kuzmina@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Чтение лекций'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Профессор'),
       (SELECT title_id FROM TITLES WHERE title_name = 'Доктор технических наук'),
       1.0,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Основное место работы'),
       NULL,
       '01.09.2007',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'бюджет')
FROM USER u
WHERE u.email = 'k.solovyov@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Консультирование студентов'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Старший преподаватель'),
       NULL,
       0.5,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Внешнее совместительство'),
       NULL,
       '01.09.2020',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'внебюджет')
FROM USER u
WHERE u.email = 'l.vasilyeva@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

INSERT INTO LECTURER (user_id, power_id, post_id, title_id, stavka, conditions_id,
                      department_id, employment_date, unemployment_date, financing_id)
SELECT u.user_id,
       (SELECT power_id FROM POWERS WHERE power_name = 'Проведение лабораторных занятий'),
       (SELECT post_id FROM POSTS WHERE post_name = 'Преподаватель'),
       NULL,
       0.5,
       (SELECT conditions_id FROM CONDITIONS WHERE condition_name = 'Основное место работы'),
       NULL,
       '01.09.2023',
       NULL,
       (SELECT financing_id FROM FINANCING_SOURCES WHERE short_name = 'бюджет')
FROM USER u
WHERE u.email = 'v.romanov@uni.example.edu'
  AND NOT EXISTS (SELECT 1 FROM LECTURER l WHERE l.user_id = u.user_id);

COMMIT;

-- ----------------------------------------------------------------------------
-- Самопроверка (выполняется при запуске через sqlite3):
-- ожидается USER = 30, LECTURER = 30, POSTS = 12, POWERS = 10, TITLES = 10,
-- CONDITIONS = 8, FINANCING_SOURCES = 5 (ROLE — 6 новых строк + 2 от приложения).
-- ----------------------------------------------------------------------------
SELECT 'ROLE', COUNT(*) FROM ROLE;
SELECT 'USER', COUNT(*) FROM USER;
SELECT 'LECTURER', COUNT(*) FROM LECTURER;
SELECT 'POSTS', COUNT(*) FROM POSTS;
SELECT 'POWERS', COUNT(*) FROM POWERS;
SELECT 'TITLES', COUNT(*) FROM TITLES;
SELECT 'CONDITIONS', COUNT(*) FROM CONDITIONS;
SELECT 'FINANCING_SOURCES', COUNT(*) FROM FINANCING_SOURCES;
