UPDATE coursework.posts SET body = $2
WHERE public_ref = $1 AND NOT is_deleted
RETURNING public_ref
