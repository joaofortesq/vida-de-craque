// Liga inglesa: cidades, clubes, estádios e nomes inventados. O condado é só uma região, para o clima e o sotaque.
(() => {
const U = window.VC.universo, { est, cid, c } = U.atalhos, k = c('en', 'en_1');
const e = (id, nome, cidade, tipo, lugares) => est('en_est_' + id, nome, 'en_' + cidade, tipo, lugares, tipo === 'grande' ? 'grande' : 'municipal'), q = (id, nome, reg, clima, marca, bairros) => cid('en_' + id, nome, 'en_' + reg, clima, marca, bairros, 'texto');
U.registra({
regioes: [['norte', 'Norte'], ['meio', 'Terras do Meio'], ['sul', 'Sul']].map(([i, n]) => ({ id: 'en_' + i, nome: n, pais: 'en' })),
estados: [['nw', 'Noroeste', 'norte'], ['ne', 'Nordeste', 'norte'], ['yk', 'Yorkshire', 'norte'], ['wm', 'Midlands Oeste', 'meio'], ['em', 'Midlands Leste', 'meio'], ['ld', 'Grande Londres', 'sul'], ['se', 'Sudeste', 'sul'], ['ea', 'Leste', 'sul']].map(([i, n, r]) => ({ id: 'en_' + i, nome: n, sigla: i.toUpperCase(), regiao: 'en_' + r })),
cidades: [
  q('cottonford', 'Cottonford', 'nw', 'chuva em qualquer mês', 'Tecelagens viradas em apartamento, tijolo vermelho e guitarra em cada porão', 'Mill Quarter, Canal Side, Northgate'),
  q('dockhaven', 'Dockhaven', 'nw', 'vento do mar, nublado', 'Docas, dois rios de gente em dia de clássico e um coro que arrepia', 'The Docks, Pier End, Hill Street'),
  q('thamesgate', 'Thamesgate', 'ld', 'nublado, ameno', 'A capital: ônibus de dois andares, parques sem fim e todo idioma do mundo no metrô', 'Bell Yard, Wharfside, Glass Hill'),
  q('tynemoor', 'Tynemoor', 'ne', 'frio, vento', 'Pontes de ferro sobre o rio e gente de camiseta na neve', 'Quayside, Keel Row, Moor End'),
  q('forgewick', 'Forgewick', 'wm', 'cinzento, ameno', 'Mais canais que ruas, forjas antigas e o melhor curry do país', 'Anvil Lane, Canal Basin, Highfields'),
  q('blackmoor', 'Blackmoor Heath', 'wm', 'cinzento', 'Terra de carvão, charneca escura e pubs com nome de bicho', 'Heath, Colliery Row, Market Place'),
  q('greenhollow', 'Greenhollow', 'em', 'ameno', 'Floresta na porta da cidade e cavernas embaixo dela', 'Oak Gate, Lace Market Row, Riverside'),
  q('chalkcliff', 'Chalkcliff', 'se', 'sol de vez em quando', 'Falésias brancas, píer com luzes e gaivota ladra de batata', 'The Pier, Lanes, Clifftop'),
  q('pinebourne', 'Pinebourne', 'se', 'o mais ameno do país', 'Pinheiros até a areia e cabanas coloridas na praia', 'Sands, Pinewood, Upper Chine'),
  q('solenthaven', 'Solenthaven', 'se', 'ameno, úmido', 'Porto de navio grande, neblina e história de partida', 'Old Harbour, Mast Street, Weald'),
  q('aireford', 'Aireford', 'yk', 'frio, chuva fina', 'Colinas em volta, mercados de vidro e orgulho de ser do norte', 'Kirk End, Arcade, Beck Side'),
  q('steelbridge', 'Steelbridge', 'yk', 'frio', 'Sete colinas, cutelarias e um rio para cada fábrica', 'Cutlers Row, Seven Hills, Furnace Park'),
  q('pendlemoor', 'Pendlemoor', 'nw', 'chuva e vento', 'Vale estreito, chaminés e lendas de bruxa', 'Mill End, Witch Hill, Station Road'),
  q('broadfen', 'Broadfen', 'ea', 'seco para o padrão inglês', 'Moinhos, barcos rasos e um céu grande demais', 'Fenside, Cathedral Close, Windmill'),
  q('honeymead', 'Honeymead', 'ld', 'nublado, ameno', 'Subúrbio de casinhas em fila, jardins e um rio calmo', 'High Street, Orchard Way, Lock End')
],
estadios: [
  e('weavers', 'Loom Lane', 'cottonford', 'grande', 74000), e('borough', 'Canal Side Stadium', 'cottonford', 'grande', 56000), e('dockhaven', 'The Quay', 'dockhaven', 'grande', 60000), e('pilots', 'Lighthouse Park', 'dockhaven', 'grande', 48000),
  e('bells', 'Bell Yard', 'thamesgate', 'grande', 60000), e('kingsmere', 'Mere Road', 'thamesgate', 'grande', 41000), e('wharfside', 'Ironworks Stadium', 'thamesgate', 'grande', 58000), e('glasshouse', 'Glass Hill Park', 'thamesgate', 'regional', 25000),
  e('keelmen', 'Keel Row Park', 'tynemoor', 'grande', 52000), e('anvil', 'Anvil Lane', 'forgewick', 'grande', 42000), e('blackmoor', 'The Heath', 'blackmoor', 'grande', 31000), e('archers', 'Oak Gate Ground', 'greenhollow', 'grande', 30000),
  e('chalkcliff', 'Clifftop Stadium', 'chalkcliff', 'grande', 31000), e('pinebourne', 'Pinewood Road', 'pinebourne', 'regional', 12000), e('solenthaven', 'Old Harbour Ground', 'solenthaven', 'grande', 32000), e('aireford', 'Beck Side', 'aireford', 'grande', 37000),
  e('steelbridge', 'Furnace Park', 'steelbridge', 'grande', 32000), e('pendlemoor', 'Mill End', 'pendlemoor', 'regional', 21000), e('broadfen', 'Fenside', 'broadfen', 'regional', 27000), e('honeymead', 'Orchard Way', 'honeymead', 'regional', 17000)
],
campeonatos: [{ id: 'en_primeira', nome: 'Liga Inglesa', curto: 'Inglaterra', pais: 'en', equipe: 'principal', formato: 'turno_e_returno', rodadas: 38, jogavel: true, divisao: 'en_1', calendario: { semana: 0, dia: 5, h: 900, pausaApos: 22, pausa: 1 } }],
clubes: [
  k('borough', 'Cottonford Borough', 'Borough', 'BOR', 'Cottonford Borough Football Club', 'cottonford', 89, 'gigante', 'borough', 'grafite#3a3d45,turquesa#22b3b0', 'nova rica, ainda ri de si mesma', 'posse até cansar o rival'),
  k('dockhaven', 'Dockhaven Athletic', 'Dockhaven', 'DOC', 'Dockhaven Athletic Football Club', 'dockhaven', 87, 'gigante', 'dockhaven', 'garrafa#15472f,coral#f2745f', 'um coro só, de arrepiar visitante', 'pressão alta e velocidade'),
  k('bells', 'Thamesgate Bells', 'Bells', 'BEL', 'Thamesgate Bells Football Club', 'thamesgate', 86, 'gigante', 'bells', 'dourado#d9a93a,vinho#6e1d33', 'exigente, gosta de futebol bonito', 'passe rápido e bola parada ensaiada'),
  k('weavers', 'Cottonford Weavers', 'Weavers', 'WEA', 'Cottonford Weavers Football Club', 'cottonford', 84, 'gigante', 'weavers', 'púrpura#6a2a7a,creme#f1e6cf', 'espalhada pelo mundo, saudosa', 'contra-ataque e peso da camisa'),
  k('kingsmere', 'Kingsmere', 'Kingsmere', 'KIN', 'Kingsmere Football Club', 'thamesgate', 83, 'grande', 'kingsmere', 'preto#15161c,lilás#a98bd0', 'impaciente com técnico', 'elenco caro e jovem'),
  k('anvil', 'Forgewick Anvil', 'Anvil', 'ANV', 'Forgewick Anvil Football Club', 'forgewick', 81, 'grande', 'anvil', 'bronze#a4702f,marinho#16264f', 'tradicional, voltou a sonhar', 'linha alta e transição'),
  k('keelmen', 'Tynemoor Keelmen', 'Keelmen', 'KEE', 'Tynemoor Keelmen Football Club', 'tynemoor', 80, 'grande', 'keelmen', 'castanho#5f3b22,branco#f4f1e6', 'a cidade inteira tem um clube só', 'intensidade do começo ao fim'),
  k('wharfside', 'Wharfside United', 'Wharfside', 'WHA', 'Wharfside United Football Club', 'thamesgate', 78, 'grande', 'wharfside', 'tijolo#b5523b,creme#f1e6cf', 'de estivadores, canta mesmo perdendo', 'força, cruzamento e segunda bola'),
  k('pilots', 'Dockhaven Pilots', 'Pilots', 'PIL', 'Dockhaven Pilots Football Club', 'dockhaven', 77, 'grande', 'pilots', 'petróleo#0f5a6b,amarelo#ffc928', 'o outro lado da cidade, com muito orgulho', 'defesa firme e bola longa'),
  k('chalkcliff', 'Chalkcliff Town', 'Chalkcliff', 'CHA', 'Chalkcliff Town Football Club', 'chalkcliff', 77, 'médio para grande', 'chalkcliff', 'branco#f4f1e6,coral#f2745f', 'bem-humorada, de praia', 'saída curta e garimpo de jovens'),
  k('glasshouse', 'Glasshouse Park', 'Glasshouse', 'GLA', 'Glasshouse Park Football Club', 'thamesgate', 76, 'médio', 'glasshouse', 'verde-água#6fcbb0,roxo#5b2f8f', 'estádio pequeno, barulho enorme', 'pontas dribladores'),
  k('archers', 'Greenhollow Archers', 'Archers', 'ARC', 'Greenhollow Archers Football Club', 'greenhollow', 75, 'médio para grande', 'archers', 'verde-escuro#1e5636,dourado#d9a93a', 'conta os títulos antigos para os netos', 'contra-ataque mortal'),
  k('honeymead', 'Honeymead', 'Honeymead', 'HON', 'Honeymead Football Club', 'honeymead', 74, 'médio', 'honeymead', 'mel#e6a21f,azul#1746b5', 'de vizinhos que se conhecem pelo nome', 'bola parada e números'),
  k('pinebourne', 'Pinebourne', 'Pinebourne', 'PIB', 'Pinebourne Football Club', 'pinebourne', 73, 'médio', 'pinebourne', 'rosa#e86a9a,cinza#4a4f57', 'pequena, agradecida', 'corrida e coragem'),
  k('aireford', 'Aireford City', 'Aireford', 'AIR', 'Aireford City Football Club', 'aireford', 73, 'médio para grande', 'aireford', 'azul-gelo#a9d3e8,marrom#5f3b22', 'fervorosa, contra todo mundo', 'marcação homem a homem'),
  k('blackmoor', 'Blackmoor Rangers', 'Blackmoor', 'BLA', 'Blackmoor Rangers Football Club', 'blackmoor', 72, 'médio', 'blackmoor', 'preto#15161c,lima#8fc031', 'de carvão e cerveja', 'linha de cinco e saída rápida'),
  k('steelbridge', 'Steelbridge Albion', 'Steelbridge', 'STE', 'Steelbridge Albion Football Club', 'steelbridge', 70, 'médio', 'steelbridge', 'aço#7d8894,laranja#e8742c', 'de cutelaria, gosta de carrinho', 'bola aérea e contato'),
  k('solenthaven', 'Solenthaven', 'Solenthaven', 'SOL', 'Solenthaven Football Club', 'solenthaven', 69, 'médio', 'solenthaven', 'marinho#16264f,areia#dcc79c', 'orgulhosa da escolinha', 'jovens da casa e toque curto'),
  k('broadfen', 'Broadfen', 'Broadfen', 'BRO', 'Broadfen Football Club', 'broadfen', 68, 'médio', 'broadfen', 'violeta#5a3a8e,amarelo#ffc928', 'gentil até com o juiz', 'ataca sempre, defende às vezes'),
  k('pendlemoor', 'Pendlemoor', 'Pendlemoor', 'PEN', 'Pendlemoor Football Club', 'pendlemoor', 68, 'pequeno', 'pendlemoor', 'musgo#4f5b2a,branco#f4f1e6', 'cidade de setenta mil, estádio de vinte e um', 'direto, físico e teimoso')
],
rivalidades: [['borough', 'weavers', 'Clássico das Tecelagens', 5], ['dockhaven', 'pilots', 'Clássico das Docas', 5], ['dockhaven', 'weavers', 'Clássico do Noroeste', 5], ['bells', 'kingsmere', 'Clássico da Capital', 5], ['wharfside', 'kingsmere', '', 4], ['glasshouse', 'chalkcliff', '', 4], ['anvil', 'blackmoor', '', 4], ['aireford', 'steelbridge', 'Clássico das Colinas', 4], ['aireford', 'weavers', '', 4], ['solenthaven', 'pinebourne', '', 3], ['honeymead', 'glasshouse', '', 3]].map(([a, b, nome, peso]) => ({ clubes: ['en_' + a, 'en_' + b], nome, peso })),
nomes: { en: { nomes: 'Jack Harry Oliver George Charlie Alfie Archie Freddie Tyler Kieran Connor Callum Liam Ryan Nathan Dominic Marcus Jordan Reece Ollie Declan Aaron Elliot Toby Lewis Kyle Ben Sam Joe Luke Ashley Curtis Jamal Kwame Tobi Rhys Owen Finlay Angus Conor', sobrenomes: 'Ashworth Barlow Bradshaw Carter Clayton Dawson Ellison Fletcher Garside Hargreaves Holloway Ingram Jennings Kirkby Lockwood Marsden Naylor Ogden Pemberton Ramsden Sutcliffe Thornton Underhill Waddington Yates Adeyemi Mensah Boateng Okafor Campbell Whitlock Redfern Haywood Bexley Croft Dunmore Easton Farrow Grantham Hensley', apelidos: 'Smudge Macca Robbo Jonno Ginge' } },
veto: ['Jordan Henderson', 'Harry Kane', 'Declan Rice', 'Ashley Young', 'Conor Gallagher', 'Kyle Walker', 'Ben White', 'Luke Shaw', 'Aaron Ramsey', 'Aaron Ramsdale', 'Marcus Rashford', 'Dominic Solanke', 'Andy Carter', 'Darren Fletcher', 'Ashley Barnes']
});
})();
