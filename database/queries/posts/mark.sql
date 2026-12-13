UPDATE coursework.posts SET body = $2, is_flagged = true
WHERE public_ref = $1
