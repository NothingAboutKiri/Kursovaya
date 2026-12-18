SELECT COALESCE(t.public_ref, p.public_ref) AS ref, p.body, p.subject, p.author
FROM coursework.posts p
LEFT JOIN coursework.posts t ON t.id = p.parent_id
WHERE NOT p.is_deleted AND NOT p.is_hidden
  AND (t.id IS NULL OR (NOT COALESCE(t.is_deleted, false) AND NOT COALESCE(t.is_hidden, false)))
ORDER BY p.id
