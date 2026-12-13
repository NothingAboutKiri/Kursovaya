INSERT INTO coursework.users (login, email, salt, password_hash)
VALUES ($1, $2, $3, $4) ON CONFLICT (login) DO NOTHING
RETURNING login
