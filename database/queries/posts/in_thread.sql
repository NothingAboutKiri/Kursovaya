SELECT p.public_ref AS ref, t.public_ref AS thread_ref, p.created_at,
       p.is_deleted, p.is_flagged, p.is_hidden,
       p.author, p.subject, p.body, p.trip_hash, pb.slug AS board
FROM coursework.posts t
JOIN coursework.posts p ON p.id = t.id OR p.parent_id = t.id
JOIN coursework.boards pb ON pb.id = p.board_id
WHERE t.public_ref = $1 AND t.is_thread AND NOT t.is_deleted AND NOT t.is_hidden
    AND NOT p.is_deleted AND NOT p.is_hidden
ORDER BY p.id
