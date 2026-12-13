INSERT INTO coursework.posts (parent_id, board_id, created_at, bumped_at, public_ref, author_login, trip_hash, author, subject, body)
VALUES (NULLIF($1::bigint, 0), $2, $3, $3, $4,
        (SELECT login FROM coursework.users WHERE login = NULLIF($5, '')),
        $6, $7, $8, $9)
RETURNING public_ref
