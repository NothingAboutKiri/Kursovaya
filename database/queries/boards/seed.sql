INSERT INTO coursework.boards (slug, section, title, description)
VALUES ($1, $2, $3, $4)
ON CONFLICT (slug) DO UPDATE
SET section = EXCLUDED.section, title = EXCLUDED.title, description = EXCLUDED.description
