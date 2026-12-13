INSERT INTO coursework.operators (username, salt, password_hash)
VALUES ($1, $2, $3) ON CONFLICT (username) DO NOTHING
