SELECT p.public_ref AS ref, COALESCE(t.public_ref, p.public_ref) AS thread_ref, p.created_at,
       p.is_deleted, p.is_flagged, p.is_hidden,
       p.author, p.subject, p.body, p.trip_hash, pb.slug AS board
FROM coursework.posts p
JOIN coursework.boards pb ON pb.id = p.board_id
LEFT JOIN coursework.posts t ON t.id = p.parent_id
WHERE p.is_deleted OR p.is_flagged
ORDER BY p.id
