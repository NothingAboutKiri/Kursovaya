SELECT m.created_at, m.action, m.operator_username,
       COALESCE(parent.public_ref, p.public_ref) AS thread_ref, p.subject
FROM coursework.moderation_log m
JOIN coursework.posts p ON p.id = m.post_id
LEFT JOIN coursework.posts parent ON parent.id = p.parent_id
ORDER BY m.id DESC
LIMIT 50
