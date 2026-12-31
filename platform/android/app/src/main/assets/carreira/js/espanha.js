// Liga espanhola: cidades, clubes, estádios e nomes inventados. A comunidade autônoma é real só para o clima e o sotaque.
// Mesmo formato do Brasil (universo.js). Quem ler a divisão de um clube no meio da carreira pergunta a VC.clube ou VC.nacional.
(() => {
const U = window.VC.universo, { est, cid, c } = U.atalhos, k = c('es', 'es_1');
const e = (id, nome, cidade, tipo, lugares) => est('es_est_' + id, nome, 'es_' + cidade, tipo, lugares, tipo === 'grande' ? 'grande' : 'municipal'), q = (id, nome, com, clima, marca, bairros) => cid('es_' + id, nome, 'es_' + com, clima, marca, bairros, 'texto');
U.registra({
regioes: [['centro', 'Centro'], ['norte', 'Norte'], ['levante', 'Levante e ilhas'], ['sul', 'Sul']].map(([i, n]) => ({ id: 'es_' + i, nome: n, pais: 'es' })),
estados: [['md', 'Madri', 'centro'], ['cl', 'Castela', 'centro'], ['ex', 'Estremadura', 'centro'], ['ar', 'Aragão', 'norte'], ['pv', 'País Basco', 'norte'], ['na', 'Navarra', 'norte'], ['ga', 'Galiza', 'norte'], ['as', 'Astúrias', 'norte'], ['ct', 'Catalunha', 'levante'], ['vc', 'Valência', 'levante'], ['ib', 'Baleares', 'levante'], ['mu', 'Múrcia', 'levante'], ['an', 'Andaluzia', 'sul'], ['cn', 'Canárias', 'sul']].map(([i, n, r]) => ({ id: 'es_' + i, nome: n, sigla: i.toUpperCase(), regiao: 'es_' + r })),
cidades: [
  q('altamesa', 'Altamesa Real', 'md', 'verão seco, inverno frio', 'Avenidas largas, terraços cheios até meia-noite e um planalto inteiro de céu', 'Puerta Alta, Las Tejas, Ribera Seca'),
  q('montclar', 'Montclar de Mar', 'ct', 'ameno, sol quase o ano todo', 'Quarteirões iguais descendo até a praia, varandas de ferro e bandeiras em cada uma', 'Eixo, Vila Marinera, Turó'),
  q('itsasalde', 'Itsasalde', 'pv', 'chuva fina, verde o ano inteiro', 'Porto de pesca, guindastes e um museu de metal na curva do rio', 'Portu, Muelle Zaharra, Mendi'),
  q('kostaberri', 'Kostaberri', 'pv', 'fresco e úmido', 'Baía em meia-lua, balcões de petiscos e gente que janta em pé', 'Kai, Hondartza, Antzoki'),
  q('azahar', 'Azahar del Río', 'an', 'calor de forno no verão', 'Laranjeiras na calçada, pátios de azulejo e palmas batidas de madrugada', 'La Torre Vieja, El Arenal, Alfarería'),
  q('albahar', 'Albahar', 'vc', 'quente, brisa do mar', 'Arrozais na beira da cidade e fogos sem precisar de motivo', 'El Cabañal Nuevo, Huerta, Marina'),
  q('vilabarro', 'Vilabarro', 'vc', 'ameno', 'Cidade pequena de fornos e chaminés, onde todo muro é azulejo', 'Hornos, Plaza Mayor, Naranjos'),
  q('bretema', 'Porto Brétema', 'ga', 'névoa, chuva e vento', 'Faróis, marisco e janelas envidraçadas olhando o Atlântico', 'Peirao, Cidade Velha, Farol'),
  q('alto_arga', 'Alto Arga', 'na', 'frio, sol de montanha', 'Muralha, ladeira e uma festa por ano que ninguém dorme', 'Casco Viejo, Murallas, Ensanche'),
  q('calima', 'Puerto Calima', 'cn', 'primavera eterna', 'Areia preta, vulcão no fundo e vento quente do deserto', 'Las Rocas, Muelle, El Volcán'),
  q('cala_mestral', 'Cala Mestral', 'ib', 'ameno, mar transparente', 'Enseadas, moinhos e uma catedral cor de areia', 'Port, Molins, Es Jardí'),
  q('valdehulla', 'Valdehulla', 'as', 'chuvoso', 'Vales verdes, minas fechadas e sidra servida do alto', 'El Pozo, La Pomarada, Estación'),
  q('ebralta', 'Ebralta', 'ar', 'vento forte, calor seco', 'Um rio largo, cúpulas de telha colorida e um vento que tem nome', 'Ribera, Coso, Delicias Altas'),
  q('paramo', 'Páramo Dorado', 'cl', 'inverno duro', 'Trigo até o horizonte e uma praça com cem arcos', 'Arcos, Trigales, Río Bajo'),
  q('encinar', 'Encinar Real', 'ex', 'quente e seco', 'Azinheiras, pontes antigas e cegonhas em cada torre', 'Puente, Torre, La Dehesa'),
  q('vega_salina', 'Vega Salina', 'mu', 'quente, pouca chuva', 'Palmeiras, salinas cor-de-rosa e hortas em volta', 'Salinas, Palmar, Centro'),
  q('sierra_alhena', 'Sierra Alhena', 'an', 'seco, neve no alto', 'Casas brancas, água correndo nas ruas e neve no fundo da foto', 'Cuesta Blanca, Vega, Mirador'),
  q('vallehierro', 'Vallehierro', 'md', 'verão seco, inverno frio', 'Bairros operários ao sul da capital, trens e campos entre prédios', 'Estación, San Vito, Polígono')
],
estadios: [
  e('corona', 'Estadio de la Corona', 'altamesa', 'grande', 78000), e('minerva', 'Estadio Minerva', 'altamesa', 'grande', 66000), e('comtal', 'Camp del Comtal', 'montclar', 'grande', 88000),
  e('arrantzale', 'Portu Berri', 'itsasalde', 'grande', 52000), e('izurde', 'Badia Zelaia', 'kostaberri', 'grande', 38000), e('giraldillo', 'Estadio de la Torre Vieja', 'azahar', 'grande', 42000), e('alfareros', 'Estadio de la Alfarería', 'azahar', 'grande', 58000),
  e('naranjal', 'Estadio de la Huerta', 'albahar', 'grande', 49000), e('azulejeros', 'Estadio de los Hornos', 'vilabarro', 'regional', 23000), e('marusia', 'Campo do Farol', 'bretema', 'regional', 29000), e('encierro', 'Estadio de las Murallas', 'alto_arga', 'regional', 23000),
  e('atlantida', 'Estadio del Volcán', 'calima', 'grande', 32000), e('talayot', 'Estadi des Molins', 'cala_mestral', 'regional', 23000), e('hulleros', 'El Pozo Viejo', 'valdehulla', 'regional', 28000), e('cierzo', 'La Ribera', 'ebralta', 'grande', 34000),
  e('trigal', 'Estadio de los Arcos', 'paramo', 'regional', 26000), e('dehesa', 'Campo de las Encinas', 'encinar', 'regional', 15000), e('palmeral', 'Estadio del Palmar', 'vega_salina', 'regional', 31000), e('granado', 'Estadio de la Cuesta Blanca', 'sierra_alhena', 'regional', 19000), e('vagoneta', 'Campo de la Estación', 'vallehierro', 'regional', 15000)
],
campeonatos: [{ id: 'es_primeira', nome: 'Liga Espanhola', curto: 'Espanha', pais: 'es', equipe: 'principal', formato: 'turno_e_returno', rodadas: 38, jogavel: true, divisao: 'es_1', calendario: { semana: 0, dia: 6, h: 1140, pausaApos: 18, pausa: 3 } }],
clubes: [
  k('corona', 'Corona Castellana', 'Corona', 'COR', 'Corona Castellana Club de Fútbol', 'altamesa', 88, 'gigante', 'corona', 'violeta#5a3a8e,marfim#f3ecd8', 'acostumada a taça, vaia vitória feia', 'paciência e golpe final'),
  k('comtal', 'Comtal de Montclar', 'Comtal', 'COM', 'Club Comtal de Montclar', 'montclar', 88, 'gigante', 'comtal', 'esmeralda#12805c,dourado#d9a93a', 'vive o clube como causa', 'posse, passe curto e meninos da base'),
  k('minerva', 'Minerva', 'Minerva', 'MIN', 'Club Deportivo Minerva', 'altamesa', 84, 'grande', 'minerva', 'azul-noite#141d3c,cobre#b4683a', 'sofre cantando', 'defesa de ferro e contra-ataque'),
  k('azulejeros', 'Azulejeros', 'Azulejeros', 'AZU', 'Azulejeros Club de Fútbol', 'vilabarro', 80, 'médio para grande', 'azulejeros', 'cobalto#2456b8,branco#f4f1e6', 'cidade pequena, clube enorme', 'bola no chão e meias espertos'),
  k('arrantzale', 'Arrantzale', 'Arrantzale', 'ARZ', 'Arrantzale Kirol Kluba', 'itsasalde', 79, 'grande', 'arrantzale', 'verde-mar#1f7a74,branco#f4f1e6', 'de pais para filhos, canta em duas línguas', 'pressão, bola aérea e intensidade'),
  k('giraldillo', 'Giraldillo', 'Giraldillo', 'GIL', 'Giraldillo Fútbol Club', 'azahar', 79, 'grande', 'giraldillo', 'grafite#3a3d45,açafrão#e0a126', 'apaixonada e supersticiosa', 'pontas abertos e noite de copa'),
  k('alfareros', 'Alfareros', 'Alfareros', 'ALF', 'Alfareros Balompié', 'azahar', 78, 'grande', 'alfareros', 'terracota#b5532f,branco#f4f1e6', 'popular, fiel na pior fase', 'técnica, drible e festa'),
  k('izurde', 'Izurde', 'Izurde', 'IZU', 'Izurde Futbol Elkartea', 'kostaberri', 77, 'médio para grande', 'izurde', 'azul-gelo#a9d3e8,marinho#16264f', 'de família, exigente com os garotos da casa', 'triangulação e base forte'),
  k('naranjal', 'Naranjal', 'Naranjal', 'NAR', 'Naranjal Club de Fútbol', 'albahar', 77, 'grande', 'naranjal', 'laranja#e8742c,petróleo#0f5a6b', 'barulhenta, cobra em voz alta', 'vertical, de muito chute'),
  k('marusia', 'Marusía', 'Marusía', 'MRS', 'Marusía Club Deportivo', 'bretema', 74, 'médio', 'marusia', 'névoa#aeb9c2,verde#1f8a4c', 'canta na chuva', 'passe e desmarque'),
  k('encierro', 'Encierro', 'Encierro', 'ENC', 'Club Atlético Encierro', 'alto_arga', 73, 'médio', 'encierro', 'verde-mata#1e5636,creme#f1e6cf', 'empurra até o último minuto', 'corrida, cruzamento e segunda bola'),
  k('talayot', 'Talayot', 'Talayot', 'TAL', 'Unió Esportiva Talayot', 'cala_mestral', 72, 'médio', 'talayot', 'roxo#5b2f8f,branco#f4f1e6', 'tranquila, até a bola rolar', 'defesa baixa e bola parada'),
  k('atlantida', 'Atlántida', 'Atlántida', 'ATL', 'Unión Deportiva Atlántida', 'calima', 72, 'médio', 'atlantida', 'preto-vulcão#1c1a1d,turquesa#22b3b0', 'de tambor e praia', 'toque lento, de quem nasceu na areia'),
  k('vagoneta', 'Vagoneta', 'Vagoneta', 'VAG', 'Agrupación Deportiva Vagoneta', 'vallehierro', 71, 'médio', 'vagoneta', 'tijolo#a63a2a,cinza#9aa0a8', 'de bairro operário, faz piada da própria sorte', 'pressão alta e pouco medo'),
  k('cierzo', 'Cierzo', 'Cierzo', 'CIE', 'Real Cierzo Deportivo', 'ebralta', 71, 'médio para grande', 'cierzo', 'verde-folha#4f9a3a,prata#c3c8cf', 'saudosa das finais antigas', 'jogo direto, com o vento a favor'),
  k('hulleros', 'Hulleros', 'Hulleros', 'HUL', 'Unión Popular Hulleros', 'valdehulla', 70, 'médio', 'hulleros', 'preto#15161c,ocre#c58a2b', 'de mineiros, orgulhosa', 'marcação forte e raça'),
  k('trigal', 'Trigal', 'Trigal', 'TRG', 'Club Deportivo Trigal', 'paramo', 70, 'médio', 'trigal', 'trigo#e2c15a,marrom#5f3b22', 'de cachecol onze meses por ano', 'organizado e frio'),
  k('palmeral', 'Palmeral', 'Palmeral', 'PLM', 'Palmeral Club de Fútbol', 'vega_salina', 70, 'médio', 'palmeral', 'salmão#ee8f7a,marinho#16264f', 'de família inteira, com lanche', 'posse e laterais que atacam'),
  k('granado', 'Granado', 'Granado', 'GRN', 'Granado Fútbol Club', 'sierra_alhena', 69, 'médio', 'granado', 'romã#a8173f,verde-claro#8ecb8f', 'barulho de estádio pequeno', 'contra-ataque e ponta rápida'),
  k('dehesa', 'Dehesa', 'Dehesa', 'DEH', 'Club Polideportivo Dehesa', 'encinar', 68, 'pequeno', 'dehesa', 'oliva#5b6b2a,preto#15161c', 'a região toda dentro de quinze mil cadeiras', 'todo mundo atrás da bola')
],
rivalidades: [['corona', 'comtal', 'O Clássico das Duas Cidades', 5], ['corona', 'minerva', 'Clássico de Altamesa', 5], ['giraldillo', 'alfareros', 'Clássico do Rio', 5], ['arrantzale', 'izurde', 'Clássico do Cantábrico', 5], ['naranjal', 'azulejeros', '', 4], ['minerva', 'vagoneta', '', 3], ['encierro', 'cierzo', '', 4], ['marusia', 'hulleros', '', 3]].map(([a, b, nome, peso]) => ({ clubes: ['es_' + a, 'es_' + b], nome, peso })),
nomes: { es: { nomes: 'Álvaro Sergio Iván Rubén Adrián Marcos Hugo Pablo Raúl Óscar Mario Jorge Víctor Nacho Diego Unai Aitor Iker Jon Gorka Pau Marc Arnau Jordi Xavi Brais Iago Antón Curro Manu Lucas Dani Javi Rodrigo Gonzalo Samuel Asier Martín Yeray', sobrenomes: 'Garrido Molina Ortega Rubio Serrano Lozano Campos Vidal Cano Prieto Calvo Gallego Pascual Herrero Nieto Arroyo Ferrer Soler Puig Roca Vila Etxeberria Goñi Arrieta Olabarri Zubieta Lema Castro Seoane Outeiro Bravo Montero Carmona Reina Heredia Luque Santana Quintero Almagro Barrios', apelidos: 'Chema Pepín Quique Rulo Lolo Manolín Tito Moha Koke_Vila Txiki' } }
});
})();
