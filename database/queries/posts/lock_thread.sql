SELECT id, board_id FROM coursework.posts
WHERE public_ref = $1 AND is_thread AND NOT is_deleted AND NOT is_hidden
FOR UPDATE
