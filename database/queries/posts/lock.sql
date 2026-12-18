SELECT id, body, subject, author FROM coursework.posts
WHERE public_ref = $1 AND NOT is_deleted
FOR UPDATE
