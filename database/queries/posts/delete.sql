UPDATE coursework.posts SET is_deleted = true
WHERE public_ref = $1 AND NOT is_deleted
RETURNING id
