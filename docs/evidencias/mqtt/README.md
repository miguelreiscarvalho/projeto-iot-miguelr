# Evidências MQTT — 13/11/2026

Capturas selecionadas do MQTT Explorer, sem telas de configuração de credenciais.
O broker observado executava como serviço na VM, não em Docker.

- [Estado ocupado](estado-ocupado.png): distância aproximada de 31,8 cm e ocupado=1.
- [Estado livre](estado-livre.png): transição para aproximadamente 116,2 cm e ocupado=0.
- [Offline](status-offline.png): status após corte da alimentação, confirmado no ensaio.
- [Retorno online](retorno-online.png): status passou de offline para online após religar.

Valores na faixa entre 30 e 40 cm preservam o estado anterior pela histerese.
As capturas comprovam mensagens observadas; não medem latência nem identificam
por hash o firmware carregado. Um intervalo próximo de 10 s é evidência parcial,
sem concluir regularidade prolongada. O retorno de novas mensagens de dados após
religar ainda não foi conferido. Não comprovam retenção por nova assinatura nem
recusa de conexões indevidas. Veja o estado completo em ../../estado-atual.md.
