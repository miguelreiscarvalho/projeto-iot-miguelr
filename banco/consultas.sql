USE ctiot;

-- 1) % do tempo ocupado nas últimas 24 h, por vaga.
--    ocupado vale 0 ou 1, então a média x 100 dá a porcentagem.
SELECT d.nome AS dispositivo,
       l.grandeza AS vaga,
       ROUND(AVG(l.valor) * 100, 1) AS pct_ocupado,
       COUNT(*) AS amostras
FROM leituras l
JOIN dispositivos d ON d.id = l.dispositivo_id
WHERE l.grandeza IN ('ocupado_1', 'ocupado_2', 'ocupado_3')
  AND l.recebido_em >= NOW() - INTERVAL 24 HOUR
GROUP BY d.nome, l.grandeza
ORDER BY l.grandeza;

-- 2) % ocupado por hora do dia, por vaga.
SELECT d.nome AS dispositivo,
       l.grandeza AS vaga,
       HOUR(l.recebido_em) AS hora,
       ROUND(AVG(l.valor) * 100, 1) AS pct_ocupado,
       COUNT(*) AS amostras
FROM leituras l
JOIN dispositivos d ON d.id = l.dispositivo_id
WHERE l.grandeza IN ('ocupado_1', 'ocupado_2', 'ocupado_3')
GROUP BY d.nome, l.grandeza, HOUR(l.recebido_em)
ORDER BY l.grandeza, hora;

-- 3) Distância média com a vaga ocupada e com ela livre.
--    Casa a linha ocupado_N com a distancia_cm_N da MESMA mensagem
--    (mesmo dispositivo e mesmo recebido_em).
SELECT d.nome AS dispositivo,
       SUBSTRING(o.grandeza, 9) AS vaga,
       IF(o.valor = 1, 'ocupada', 'livre') AS estado,
       ROUND(AVG(dist.valor), 1) AS dist_media_cm,
       COUNT(*) AS amostras
FROM leituras o
JOIN leituras dist
  ON dist.dispositivo_id = o.dispositivo_id
 AND dist.recebido_em = o.recebido_em
 AND dist.grandeza = CONCAT('distancia_cm_', SUBSTRING(o.grandeza, 9))
JOIN dispositivos d ON d.id = o.dispositivo_id
WHERE o.grandeza IN ('ocupado_1', 'ocupado_2', 'ocupado_3')
GROUP BY d.nome, SUBSTRING(o.grandeza, 9), IF(o.valor = 1, 'ocupada', 'livre')
ORDER BY vaga, estado;

-- 4) Última mudança de estado de cada vaga.
--    LAG pega o valor da leitura anterior; mudança = valor diferente do anterior.
SELECT d.nome AS dispositivo,
       r.vaga,
       IF(r.estado = 1, 'passou a OCUPADA', 'passou a LIVRE') AS mudanca,
       r.recebido_em
FROM (
    SELECT m.dispositivo_id, m.vaga, m.estado, m.recebido_em,
           ROW_NUMBER() OVER (PARTITION BY m.dispositivo_id, m.vaga
                              ORDER BY m.recebido_em DESC, m.id DESC) AS rn
    FROM (
        SELECT l.id, l.dispositivo_id, l.grandeza AS vaga,
               l.valor AS estado, l.recebido_em,
               LAG(l.valor) OVER (PARTITION BY l.dispositivo_id, l.grandeza
                                  ORDER BY l.recebido_em, l.id) AS anterior
        FROM leituras l
        WHERE l.grandeza IN ('ocupado_1', 'ocupado_2', 'ocupado_3')
    ) m
    WHERE m.anterior IS NOT NULL AND m.estado <> m.anterior
) r
JOIN dispositivos d ON d.id = r.dispositivo_id
WHERE r.rn = 1
ORDER BY r.vaga;