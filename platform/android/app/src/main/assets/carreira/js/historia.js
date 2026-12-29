// História: conversas, decisões, empresários, conselheiros, peneira, propostas e finais.
(() => {
const VC = window.VC, D = VC.dados, V = VC.vida, H = VC.historia = {};
const U = () => VC.ui, S = () => VC.S, f = (q, t) => U().fala(q, t), e = (q, t, o) => U().escolha(q, t, o), ap = () => V.ap();
const pode = p => S().at.pers === p;
const tem = k => !!S().flags[k];
const rel = k => S().rel[k];

// ---------- Quem está onde, conforme dia e hora ----------
H.onde = () => {
  const s = S(), m = s.min, d = s.dia, w = (d - 1) % 7, r = [], p = (id, x, z, ang = 0, area = 'cidade') => r.push({ id, x, z, ang, area }); if (s.fase === 'fim') return r;
  if (m < 420 || m > 1110) p('mae', 402.9, 398, 1.2, 'casa'); else p('mae', 459.4, 397.35, 0, 'padaria'); if (m > 1140 || m < 390) p('pai', 402.4, 402.2, 2.6, 'casa');
  if (w < 6 && m > 440 && m < 740) p('marlene', 49.5, -9.4, -1.2);
  if (w < 6 && m > 450 && m < 705) p('biel', 43.4, -12.6, .5); else if (m > 900 && m < 1140) p('biel', -29.6, 40.2, -2.2);
  if (w < 5 && m > 600 && m < 720) p('pai', 1123.6, 395.9, 0, 'rodoviaria'); if (s.fase !== 'semana' && w < 6 && m > 760 && m < 1080) p('marlene', 1239.2, 397.3, .5, 'sede'); if (s.fase !== 'semana' && w < 5 && m > 540 && m < 1110) p('helena', 1178.4, 397.2, 0, 'agencia');
  if (m > 720 && m < 1170) p('tonho', -30.4, 48.4, -1.4);
  if (d >= 2 && !tem('regisFora') && ((m > 900 && m < 1170))) p('regis', -24.5, 36.4, 2.8);
  if (d >= 3 && m > 900 && m < 1140 && s.fase === 'semana') p('helena', -65.2, 3.4, -1.9);
  if (w === 4 && m > 990 && m < 1230 && s.fase === 'semana') p('nestor', -12.5, 36.6, 0);
  for (const g of VC.interiores.presentes(s.pos.area, m, d)) r.push(g);
  return r;
};
// Conversas novas disponíveis (marcadas com ! no mundo)
H.novidade = id => {
  const s = S(), d = s.dia, m = s.min; if (s.fase === 'fim') return null; const sem = s.fase === 'semana';
  return { mae: sem && !tem('mae1') ? C.mae1 : sem && d >= 3 && d <= 4 && m > 1080 && !tem('mae2') ? C.mae2 : sem && tem('regisAssinou') && !tem('mae3') ? C.mae3 : sem && d === s.peneira - 1 && m > 1080 && !tem('mae4') ? C.mae4 : null,
    pai: sem && d >= 2 && !tem('pai1') ? C.pai1 : null, marlene: sem && !tem('marlene1') ? C.marlene1 : sem && s.stats.treinos >= 2 && d >= 4 && !tem('marlene2') ? C.marlene2 : s.fase === 'base' && !tem('base1') ? C.base1 : null,
    biel: sem && !tem('biel1') ? C.biel1 : sem && d >= 3 && d <= 5 && !tem('biel2') ? C.biel2 : null, tonho: !tem('tonho1') ? C.tonho1 : sem && d >= 4 && rel('tonho') >= 45 && !tem('tonho2') ? C.tonho2 : null,
    regis: sem && !tem('regis1') ? C.regis1 : sem && d >= 5 && tem('regisAssinou') && !tem('regis2') ? C.regis2 : sem && d >= 4 && !tem('regisAssinou') && !tem('regis3') ? C.regis3 : null, helena: sem && !tem('helena1') ? C.helena1 : null, nestor: tem('jogoNestor') && !tem('nestor1') ? C.nestor1 : null }[id] || null;
};
H.falar = async id => { if (VC.interiores.fig[id]) return VC.interiores.conversa(id); const n = H.novidade(id); if (n) await n(); else await papo(id); VC.save.gravar(S()); };

const C = H.cenas = {};
C.abertura = async () => {
  await f(null, 'Nova Araçá, segunda-feira, 6h30. No mural da padaria da sua mãe tem um papel que você leu tantas vezes que já sabe de cor: “PENEIRA. Domingo, 9h, Estádio Municipal.”');
  await f(null, 'Sete dias. Vão olheiros. Vai o Pinhal Alto, o time da cidade. Dizem que vai até alguém do Litoral Atlético, clube grande de verdade.');
  await C.mae1();
};
C.mae1 = async () => {
  S().flags.mae1 = S().dia;
  await f('mae', `Bom dia, ${ap()}. Tem pão na mesa. Senta um minuto, antes que eu vá abrir a padaria.`);
  await f('mae', 'Eu vi o papel da peneira. A Marlene passou no balcão e disse que quem quiser pode treinar no CT esta semana, às oito. E a escola é uma e meia. As duas coisas cabem no dia, se você quiser que caibam.');
  await e('mae', 'Então me diz, sem enfeitar: como vai ser essa semana?', [
    { t: 'Treino e escola. Os dois, todo dia.', ef: { rel: { mae: 7, pai: 4 }, img: -4, flag: 'prometeuEscola', diario: 'Prometeu à mãe levar treino e escola juntos.' }, r: 'Vou cobrar. Com carinho, mas vou.' },
    { t: 'Essa semana é só bola, mãe. É a minha chance.', ef: { rel: { mae: -5, pai: -6 }, moral: 6, img: 5, flag: 'soBola', diario: 'Avisou em casa que a semana seria só de bola.' }, r: 'Eu entendo a vontade. Só não me peça para achar bonito.' },
    { t: 'Eu estou com medo de não passar.', ef: { rel: { mae: 8 }, moral: 3, diario: 'Contou à mãe que estava com medo.' }, r: 'Medo é bom sinal, filho. A gente só tem medo do que importa.' },
    ...(pode('ambicioso') ? [{ t: 'Um dia eu compro essa padaria inteira pra você.', ef: { rel: { mae: 4 }, img: 6, moral: 6, diario: 'Prometeu comprar a padaria para a mãe.' }, r: 'Primeiro compra o leite, que acabou. Vai, come.' }] : [])]);
  await f('mae', 'Come antes de sair e dorme cedo. O CT fica na avenida, passando o estádio. Se se perder, olha o mapa no celular.');
};
C.mae2 = async () => {
  S().flags.mae2 = S().dia; const am = V.util(S().dia + 1);
  await f('mae', 'Filho, me escuta uma coisa. A Jussara, que fica no balcão comigo, está com a menina doente. Amanhã cedo eu fico sozinha com a fila do pão.');
  await e('mae', 'Eu precisava de você das sete e meia às nove e meia. Sei que é a hora do treino.', [
    { t: 'Eu cubro. O treino espera.', nota: 'Perde o treino de amanhã, ganha R$ 50', ef: { rel: { mae: 12, pai: 6 }, img: -7, flag: 'turnoSim', diario: 'Aceitou cobrir o balcão da padaria na hora do treino.' }, r: 'Obrigada, meu amor. Avisa a Marlene. Gente séria entende quando a gente avisa.' },
    { t: 'Não posso faltar agora, mãe. Desculpa.', ef: { rel: { mae: -7, marlene: 2 }, flag: 'turnoNao', diario: 'Não pôde ajudar a mãe na padaria.' }, r: 'Tá bom. Eu dou um jeito. Sempre dei.' },
    { t: 'E se eu pedir para o Biel ajudar você?', nota: 'Depende da amizade', ef: {}, r: rel('biel') >= 55 ? 'O Biel? Aquele come mais do que vende. Mas liga, vai.' : 'Acho que ele não vem, filho. Mas obrigada por pensar.', faz: () => V.muda(rel('biel') >= 55 ? { rel: { mae: 6, biel: 3 }, diario: 'Convenceu o Biel a cobrir o balcão.' } : { rel: { mae: -3 }, diario: 'O Biel não quis cobrir o balcão.' }) }]);
};
C.mae3 = async () => {
  S().flags.mae3 = S().dia; await f('mae', 'Achei um papel na sua mochila. “Exclusividade de representação.” Com a sua assinatura, e sem a minha.');
  await e('mae', 'Você tem ' + S().at.idade + ' anos. Quem é esse Régis Falcão?', [
    { t: 'Errei. Eu devia ter falado com você antes.', ef: { rel: { mae: 6, pai: 3 }, img: -4, flag: 'confessou', diario: 'Assumiu para a mãe que assinou sem avisar.' }, r: 'Papel assinado por menor sem responsável vale pouco. Mas a confiança vale muito. Vamos resolver juntos.' },
    { t: 'Ele vai me levar para um time grande!', ef: { rel: { mae: -9, pai: -6 }, img: 7, diario: 'Brigou com a mãe por causa do empresário.' }, r: 'Quem quer o seu bem não tem medo de falar com a sua mãe.' }]);
};
C.mae4 = async () => { S().flags.mae4 = S().dia; await f('mae', S().escola.pres >= 3 && tem('prometeuEscola') ? 'Você prometeu e cumpriu. A escola ligou para elogiar, acredita? Já passei a sua camisa.' : 'A sua camisa está passada em cima da cadeira. Amanhã é o dia.'); await e('mae', 'Quer que eu vá, ou você fica mais nervoso?', [{ t: 'Vai. Quero te ver na arquibancada.', ef: { rel: { mae: 7 }, moral: 8, flag: 'maeVai' }, r: 'Então eu fecho a padaria. Primeira vez em nove anos.' }, { t: 'Melhor não. Eu te conto tudo depois.', ef: { atr: { cnc: .4 }, moral: 1 }, r: 'Tudo mesmo, hein. Até o que der errado.' }]); };
C.pai1 = async () => {
  S().flags.pai1 = S().dia; await f('pai', 'Dirigi doze horas hoje. Sabe quantos passageiros me contaram que quase foram jogador? Três. Um deles era bom mesmo, eu vi jogar.');
  await e('pai', 'Não estou dizendo para desistir. Estou perguntando: se não der, o que sobra?', [
    { t: 'Sobra a escola. Por isso eu não largo.', ef: { rel: { pai: 9 }, atr: { dis: .4 }, img: -4, diario: 'Convenceu o pai de que tem um plano B.' }, r: 'Era só isso que eu queria ouvir. Então vai lá e joga solto.' },
    { t: 'Se eu pensar nisso, já perdi.', ef: { rel: { pai: -5 }, atr: { men: .5 }, img: 5, diario: 'Disse ao pai que não pensa em plano B.' }, r: 'Bonito em filme. Na linha 12, às cinco da manhã, é outra coisa.' },
    { t: 'Por que o senhor nunca me viu jogar?', ef: { rel: { pai: 5 }, moral: 4, flag: 'paiPensou', diario: 'Perguntou ao pai por que ele nunca foi ver um jogo.' }, r: '…Vou trocar uma escala aí. Não prometo. Mas vou tentar.' }]);
};
C.marlene1 = async () => {
  S().flags.marlene1 = S().dia; await f('marlene', `Então você é o ${ap()}, da padaria. Marlene Duarte. Joguei onze anos, operei o joelho três vezes e treino a base há nove.`);
  await f('marlene', 'Aqui é simples. Treino às oito, de segunda a sexta. Sábado às nove, leve. Quem chega atrasado treina, mas eu anoto. Quem some, eu também anoto.');
  await e('marlene', `Me diga uma coisa que eu não vejo olhando: por que você quer isso, ${D.POS[S().at.pos].n.toLowerCase()}?`, [
    { t: 'Porque eu trabalho mais que os outros.', ef: { rel: { marlene: 5 }, atr: { dis: .4 }, img: -3 }, r: 'Então prove. Falar isso eu escuto toda semana.' },
    { t: 'Porque eu sou melhor que os outros.', ef: { rel: { marlene: pode('indisciplinado') ? -5 : -2 }, moral: 5, img: 8 }, r: 'Ótimo. No domingo tem setenta que também são.' },
    { t: 'Porque quando eu jogo, a cabeça fica quieta.', ef: { rel: { marlene: 7 }, atr: { cnc: .4 } }, r: 'Hum. Essa eu não escuto sempre. Vai se trocar.' }]);
};
C.marlene2 = async () => {
  S().flags.marlene2 = S().dia; const s = S(), faltou = s.faltasTreino || 0;
  await f('marlene', faltou > 1 ? 'Tenho duas colunas no caderno: o que você faz com a bola e o que você faz com o relógio. A segunda está feia.' : 'Tenho visto você. Não vou elogiar demais, porque elogio cansa a perna.');
  await e('marlene', s.fadiga > 50 ? 'E você está se arrastando. Corpo cansado mente para a cabeça. Vai descansar ou vai teimar?' : 'No domingo vão olhar uma coisa que ninguém conta para vocês: o que você faz quando erra. O que você faz?', s.fadiga > 50 ? [
    { t: 'Vou descansar hoje à tarde.', ef: { rel: { marlene: 6 }, fadiga: -8 }, r: 'Isso também é treino.' }, { t: 'Descanso depois da peneira.', ef: { rel: { marlene: -4 }, atr: { men: .4 } }, r: 'Então torça para o músculo concordar.' }] : [
    { t: 'Corro atrás da bola que eu perdi.', ef: { rel: { marlene: 8 }, atr: { des: .4, men: .3 } }, r: 'Resposta certa. Agora faz.' }, { t: 'Peço a bola de novo.', ef: { rel: { marlene: 5 }, atr: { dec: .4, lid: .3 }, img: 3 }, r: 'Corajoso. Só não peça parado.' }, { t: 'Fico com raiva de mim.', ef: { rel: { marlene: 3 }, flag: 'respira' }, r: 'Normal. Solta o ar antes da próxima bola. Uma vez só. Parece bobo e funciona.' }]);
};
C.biel1 = async () => {
  S().flags.biel1 = S().dia; await f('biel', `Olha quem apareceu! ${ap()}, eu me inscrevi também. Na sua posição, ainda por cima. Sacanagem, né?`);
  await e('biel', 'A gente joga junto desde os seis anos. Como fica domingo?', [
    { t: 'Que passem os dois.', ef: { rel: { biel: 8 }, img: -4, diario: 'Combinou com o Biel de torcerem um pelo outro.' }, r: 'Fechou. Mas se tiver uma vaga só, eu não vou chorar por você, não.' },
    { t: 'Domingo eu não te conheço.', ef: { rel: { biel: -7 }, atr: { men: .5 }, img: 6, flag: 'rival', diario: 'Avisou ao Biel que domingo não tem amizade.' }, r: 'Eita. Tá bom, craque. Anotado.' },
    { t: 'Aposto uma coxinha que eu jogo mais.', ef: { rel: { biel: 6 }, moral: 4, flag: 'coxinha', diario: 'Apostou uma coxinha com o Biel.' }, r: 'Apostado! Com catupiry, que eu sou caro.' }]);
};
C.biel2 = async () => {
  S().flags.biel2 = S().dia; await f('biel', 'Sexta, nove da noite, na praça. Aniversário da Lari, som, a turma toda. Todo mundo vai.');
  await e('biel', 'Dois dias antes da peneira, eu sei. Mas a gente volta cedo. Mais ou menos.', [
    { t: 'Tô dentro!', ef: { rel: { biel: 7 }, moral: 5, flag: 'festaSim', diario: 'Topou ir à festa na sexta antes da peneira.' }, r: 'É disso que eu tô falando!' }, { t: 'Vou, mas às dez eu tô em casa.', ef: { rel: { biel: 4 }, flag: 'festaSim', diario: 'Topou passar rápido na festa de sexta.' }, r: 'Dez e meia e não se fala mais nisso.' }, { t: 'Essa eu passo. Quero dormir.', ef: { rel: { biel: -4 }, atr: { dis: .4 }, img: -4, flag: 'festaNao', diario: 'Recusou a festa para descansar.' }, r: 'Chato. Mas um chato focado, vai.' }]);
};
C.tonho1 = async () => {
  S().flags.tonho1 = S().dia; await f('tonho', 'Ponta-direita. Camisa sete. Em 1984 eu fiz teste no Rio e passei. Sabia disso?');
  await f('tonho', 'Assinei com um sujeito de terno, que prometeu apartamento e chuteira importada. Seis meses depois o clube queria me escalar e o papel dele não deixava. Voltei de ônibus.');
  await e('tonho', 'Você tem jeito com a bola, menino. Quer um conselho de velho ou quer jogar?', [
    { t: 'Quero o conselho.', ef: { rel: { tonho: 10 }, flag: 'conselho', diario: 'Ouviu de Seu Tonho: não assinar nada sem levar para casa.' }, r: 'Não assina nada em pé. Leva para casa, dorme e pede para alguém que te ama ler. Quem tem pressa é quem ganha com a pressa.' },
    { t: 'Me ensina um truque de campo.', ef: { rel: { tonho: 6 }, atr: { dri: .5, dec: .3 } }, r: 'Olha antes da bola chegar. Quem só olha depois já está atrasado.' },
    { t: 'O senhor se arrepende?', ef: { rel: { tonho: 9 }, moral: 2, atr: { dec: .4 } }, r: 'De ter tentado, nunca. De não ter perguntado, todo dia.' }]);
};
C.tonho2 = async () => { S().flags.tonho2 = S().dia; await f('tonho', 'Olha, eu vi o seu jogo. Você prende o ar antes de decidir. Todo mundo prende.'); await f('tonho', 'Solta o ar e depois faz. Parece bobagem. Treina isso comigo aqui, dez minutos.'); const q = await VC.tarefas.respira(); await f('tonho', q > .6 ? 'Isso. Ouviu como o mundo ficou quieto?' : 'Está com pressa até para respirar. Mas pegou a ideia. Treina em casa.'); V.muda({ flag: 'respira', rel: { tonho: 4 }, diario: 'Seu Tonho ensinou a respirar antes da jogada.' }); U().toast('Aprendeu: respirar antes da jogada. Finalização e concentração melhores em campo.'); };
C.regis1 = async () => {
  S().flags.regis1 = S().dia; await f('regis', `${ap()}! Régis Falcão, Falcão Sports. Eu já vi mil garotos e parei o carro por causa de você. Não faço isso.`);
  await f('regis', 'Trezentos reais na mão, agora, para comprar uma chuteira decente. Você assina aqui a exclusividade e domingo eu coloco o seu nome na mesa do Litoral.');
  const o = [
    { t: 'Me dá a caneta.', nota: 'Ganha R$ 300. Exclusividade de três anos', ef: { din: 300, rel: { regis: 25, tonho: -6 }, img: 8, flag: 'regisAssinou', diario: 'Assinou exclusividade com Régis Falcão sem avisar a família.' }, r: 'Garoto esperto! Não comenta em casa ainda, tá? Família às vezes não entende de negócio.' },
    { t: 'Só assino com a minha mãe junto.', ef: { rel: { regis: -8, mae: 4 }, img: -4, flag: 'regisCasa', diario: 'Disse a Régis que só assina com a mãe junto.' }, r: 'Claro, claro… Eu passo lá. Só que oportunidade tem hora, viu?' },
    { t: 'Não, obrigado.', ef: { rel: { regis: -12 }, flag: 'regisNao', diario: 'Recusou o dinheiro de Régis Falcão.' }, r: 'Vai se lembrar do meu cartão no domingo à noite.' }];
  if (tem('conselho')) o.push({ t: 'Quem tem pressa é quem ganha com a pressa.', ef: { rel: { regis: -20, tonho: 8 }, atr: { dec: .5 }, flag: ['regisNao', 'regisFora'], diario: 'Usou o conselho de Seu Tonho e dispensou Régis.' }, r: 'Quem te ensinou isso? …Aquele velho do banco. Perdi meu tempo.' });
  await e('regis', 'E aí? A caneta é boa, o papel é simples.', o);
};
C.regis2 = async () => {
  S().flags.regis2 = S().dia; await f('regis', 'Craque, coisa rápida. Se perguntarem no domingo, você nunca se machucou e está treinando em dois períodos. E, se vier proposta, quem fala sou eu.');
  await e('regis', 'Combinado?', [{ t: 'Combinado.', ef: { rel: { regis: 6 }, img: 5, flag: 'mentira', diario: 'Topou mentir sobre o próprio corpo a pedido de Régis.' }, r: 'Profissional. Gostei.' }, { t: 'Eu não vou mentir para médico nenhum.', ef: { rel: { regis: -10, marlene: 3 }, atr: { dis: .4 }, diario: 'Recusou mentir para os avaliadores.' }, r: 'Ninguém falou em mentir. Falei em… organizar a informação.' }, { t: 'Quero desfazer o contrato.', ef: { din: -Math.min(300, Math.max(0, S().din)), rel: { regis: -25, mae: 5 }, flag: 'regisFora', diario: 'Devolveu o dinheiro e rompeu com Régis.' }, faz: () => { delete S().flags.regisAssinou; }, r: 'Devolve o que recebeu, então. E boa sorte sem mim, garoto.' }]);
};
C.regis3 = async () => { S().flags.regis3 = S().dia; await f('regis', 'Ainda dá tempo. Quinhentos. E eu falo com a sua mãe depois do domingo, prometo.'); await e('regis', 'Quinhentos reais, ' + ap() + '.', [{ t: 'Tá bom. Assino.', nota: 'Ganha R$ 500. Exclusividade de três anos', ef: { din: 500, rel: { regis: 25, mae: -4 }, img: 8, flag: 'regisAssinou', diario: 'Aceitou R$ 500 e assinou com Régis Falcão.' }, r: 'Sabia que você era inteligente.' }, { t: 'A resposta é não. Para sempre.', ef: { rel: { regis: -15 }, atr: { dis: .3 }, moral: 4, flag: 'regisFora', diario: 'Disse o último não a Régis.' }, r: 'Tá. Tem um Biel aí que talvez pense diferente.' }]); };
C.helena1 = async () => {
  S().flags.helena1 = S().dia; const ass = tem('regisAssinou'); await f('helena', `Oi, ${ap()}. Helena Prado. Cuido da carreira de atletas jovens. Antes que você pergunte: eu não vim com contrato, vim com três perguntas.`);
  await f('helena', `A sua mãe sabe que você está aqui? Você foi à escola esta semana? E dormiu quantas horas? ${S().escola.pres >= 2 ? 'Vejo que a escola está em dia. Isso conta mais do que parece.' : 'A escola conta, viu? Clube sério pede boletim.'}`);
  const o = [{ t: 'Quanto a senhora cobra?', ef: { rel: { helena: 5 }, atr: { dec: .3 } }, r: 'De menor de idade, nada. Se um dia você virar profissional, dez por cento, com a sua família lendo cada linha.', seg: 1 }, { t: 'Pode conversar com a minha mãe na padaria?', ef: { rel: { helena: 12, mae: 6 }, flag: 'helenaOk', diario: 'Levou Helena Prado para conversar com a mãe.' }, r: 'Era exatamente o que eu queria ouvir. Passo lá amanhã, às seis.' }, { t: 'Já tenho empresário.', ef: { rel: { helena: -4 } }, r: ass ? 'O Régis. Eu sei. Guarda o meu número mesmo assim. Papel assinado por menor sem responsável dá para questionar.' : 'Tudo bem. Guarda o meu número.' }];
  const i = await e('helena', 'Pode perguntar o que quiser também.', o);
  if (o[i].seg) await e('helena', 'Quer que eu acompanhe você no domingo?', [{ t: 'Quero. Mas fala com a minha mãe primeiro.', ef: { rel: { helena: 10, mae: 6 }, flag: 'helenaOk', diario: 'Pediu a Helena que falasse com a mãe.' }, r: 'Combinado. Amanhã eu passo na padaria.' }, { t: 'Vou pensar.', ef: { rel: { helena: 3 } }, r: 'Pense. Eu não tenho pressa.' }]);
};
C.nestor1 = async () => { const s = S(); s.flags.nestor1 = s.dia; const n = s.flags.notaNestor; await f('nestor', n >= 7.3 ? 'Nestor Paiva, Litoral Atlético. Eu vim ver outro garoto. Vou embora com dois nomes no caderno.' : n >= 6 ? 'Nestor Paiva, Litoral Atlético. Tem coisa boa aí. E tem coisa crua. Domingo eu olho de novo.' : 'Nestor Paiva. Dia ruim, né? Acontece. O que eu quero ver é o domingo.'); await e('nestor', 'O que você achou do seu jogo?', [{ t: 'Posso mais. Errei na hora de soltar a bola.', ef: { rel: { nestor: 9 }, atr: { dec: .4 } }, r: 'Quem se enxerga, melhora. Anotado.' }, { t: 'Fui o melhor em campo.', ef: { rel: { nestor: n >= 7.3 ? 5 : -7 }, img: 7 }, r: n >= 7.3 ? 'Hoje, foi. Confirma no domingo.' : 'Hm. Eu estava assistindo ao mesmo jogo.' }, { t: 'O time ajudou muito.', ef: { rel: { nestor: 5, biel: 3 }, img: -5 }, r: 'Bom. Vestiário também se avalia.' }]); };
C.base1 = async () => {
  const s = S(); s.flags.base1 = s.dia; await f('marlene', `Bom dia, ${ap()}. Agora eu posso falar: bem-vindo. A sua camisa está no armário ${s.at.pos === 'GOL' ? '1' : '10'}.`); await f('marlene', s.contrato.clube === 'litoral' ? 'O Litoral pediu que você siga comigo até a mudança para Porto Marlim. Não vou pegar leve por isso.' : 'Esquece a peneira. Aquilo foi a porta. Hoje começa a escada.');
  await e('marlene', 'Primeiro treino de verdade. Alguma pergunta?', [{ t: 'Só uma: por onde eu começo?', ef: { rel: { marlene: 5 }, moral: 6 }, r: 'Pelo aquecimento, como todo mundo.' }, { t: 'Quando eu subo de categoria?', ef: { rel: { marlene: -2 }, img: 5, moral: 4 }, r: 'Quando eu parar de precisar responder isso.' }]); (s.guarda ||= ['basico']).includes('uniforme') || s.guarda.push('uniforme'); s.at.look = 'uniforme'; VC.principal.refazBoneco(); V.diario('Vestiu pela primeira vez a camisa da base.'); V.post('Pinhal Alto EC', `${ap()} já treina com a base. Boa sorte, garoto!`, 1);
};

// ---------- Papo do dia a dia: muda conforme o que aconteceu ----------
// Convites do dia: cada um vira uma tarefa de verdade
const convite = async id => {
  const s = S(), h = s.hoje, T = VC.tarefas; if (s.energia < 15 || s.fase === 'fim') return false; const cp = V.proximo(), folga = cp && cp.dia === s.dia ? cp.h - s.min : 999;
  if (id === 'biel' && !h.x1 && s.min > 900 && !s.lesao) { const i = await e('biel', 'Bora um contra um? Quem perder paga o suco.', [{ t: 'Bora!', nota: '30 min no Campo da Vila', off: folga < 35, ef: {} }, { t: 'Hoje não.', ef: {} }]); if (i) return false; h.x1 = 1; const r = await VC.principal.joga({ modo: 'duelo', campo: 'varzea', nivel: 40 + s.dia * .3, titulo: 'Um contra um com o Biel' }), g = r.nota >= 55; V.muda({ passa: 30, energia: -7, fadiga: 6, moral: g ? 5 : -1, din: g ? 0 : -6, rel: { biel: g ? 3 : 5 }, atr: { dri: .12 + r.nota / 900 } }); s.x1 = s.x1 || [0, 0]; s.x1[g ? 0 : 1]++; await f('biel', (g ? 'Tá, tá. O suco é meu. Sorte.' : 'Suco de laranja, sem gelo, por favor. Você paga.') + ` Placar geral: você ${s.x1[0]}, eu ${s.x1[1]}.`); return true; }
  if (id === 'mae' && s.pos.area === 'padaria' && !h.compras && s.min > 600 && s.min < 1140 && s.dia % 3 === 2) { const i = await e('mae', 'Filho, faltou coisa na cozinha. Você corre no mercado para mim?', [{ t: 'Vou agora.', nota: '40 min. Fica com o troco', off: folga < 45, ef: {} }, { t: 'Agora não dá, mãe.', ef: { rel: { mae: -1 } } }]); if (i) return false; h.compras = 1; const r = await T.compras(); if (!r) { V.muda({ passa: 20, rel: { mae: -2 } }); return true; } const bom = r.certos === 3 && !r.extra; V.muda({ passa: 40, din: bom && r.troco ? 10 : 4, energia: -3, rel: { mae: bom ? 5 : 2 }, atr: { cnc: r.troco ? .08 : 0 }, diario: 'Fez as compras da padaria.' }); await f('mae', bom ? 'Tudo certo, e ainda trouxe o troco. Fica com ele.' : r.certos < 3 ? 'Faltou coisa, filho. Mas obrigada por ir.' : 'E esse extra aqui? Você é igual ao seu pai.'); return true; }
  if (id === 'mae' && !h.marmita && s.min > 540 && s.min < 690 && s.dia % 4 === 3) { const i = await e('mae', 'O seu pai saiu sem a marmita de novo. O ônibus dele para na rodoviária até meio-dia.', [{ t: 'Eu levo para ele.', nota: '30 min, corrida', off: folga < 35, ef: {} }, { t: 'Ele compra um pastel lá.', ef: { rel: { pai: -1 } } }]); if (i) return false; h.marmita = 1; const r = await T.marmita(); if (r) { await f('pai', VC.um(['Atravessou a cidade por causa de arroz e feijão? …Obrigado, filho.', 'Marmita quente. Hoje a linha 12 vai sair cantando.'])); V.muda({ passa: 30, energia: -5, moral: 4, rel: { pai: 6, mae: 3 }, atr: { res: .1 }, diario: 'Levou a marmita do pai na rodoviária.' }); } else V.muda({ passa: 30, rel: { pai: -1 }, diario: 'Não chegou a tempo com a marmita do pai.' }); return true; }
  return false;
};
const papo = async id => {
  const s = S(), h = s.hoje, k = 'papo_' + id, ja = h[k]; h[k] = 1; const l = [];
  if ((id === 'mae' || id === 'pai') && await VC.presente(id)) return;
  if (id === 'mae') { if (s.fome < 35) l.push('Você está com cara de fome. Tem comida na mesa, ou passa no balcão.'); if (s.escola.falta > 1) l.push('A escola ligou de novo. Eu não quero brigar, eu quero entender.'); if (s.lesao) l.push('Esse machucado aí. A clínica do bairro atende, viu? Não brinca com isso.'); if (s.sono && s.sono < 6) l.push('Ouvi você chegando tarde. Olheira não ganha jogo.'); l.push('Vai com calma, meu craque. E me manda mensagem.', 'Vendi quarenta sonhos hoje. Trouxe um pra você.'); }
  if (id === 'pai') l.push('Boa noite. Hoje o trânsito estava um inferno. E o treino?', s.fase === 'base' ? 'Contei para o ônibus inteiro. O ônibus inteiro.' : 'Vi um pedaço do jogo do Litoral hoje. Eles correm, viu?');
  if (id === 'marlene') { if (s.faltasTreino) l.push(`${s.faltasTreino} falta${s.faltasTreino > 1 ? 's' : ''} no caderno. Presença não apaga, mas compensa.`); if (s.fadiga > 60) l.push('Você está carregado. Escolha a intensidade com a cabeça.'); l.push('O campo não mente. Bora.', 'Bola no chão e cabeça em cima.'); }
  if (id === 'biel') l.push(tem('rival') ? 'Fala, adversário.' : 'Bora bater uma bola mais tarde?', 'Treinei falta até escurecer. Acertei uma. Mas que uma!', tem('coxinha') ? 'Já escolhi o sabor da minha coxinha.' : 'Tô sentindo que domingo vai ser grande.');
  if (id === 'tonho') l.push('Senta aí. O jogo a gente enxerga melhor do banco.', 'Chuteira nova não faz gol. Mas ajuda a não escorregar.', 'Craque é quem faz o simples na hora difícil.');
  if (id === 'regis') l.push(tem('regisAssinou') ? 'Deixa comigo, craque. Domingo é nosso.' : 'A oferta continua de pé. Por enquanto.');
  if (id === 'helena') l.push(tem('helenaOk') ? 'Conversei com a sua mãe. Mulher séria. Domingo estarei lá.' : 'Sem pressa. Boa semana de treino.');
  if (id === 'nestor') l.push('Estou trabalhando, garoto. Joga que eu olho.');
  await f(id, VC.um(l.slice(0, Math.max(1, l.length)))); if (await convite(id)) return; if (!ja) V.muda({ rel: { [id]: 1 }, passa: 5 }, id === 'regis');
};

// ---------- Peneira ----------
H.peneira = async () => {
  const s = S(), tarde = s.min > 550, seg = s.tentativa > 1; s.hoje.peneira = 1; s.flags['peneira' + s.tentativa] = s.dia;
  await f(null, seg ? 'Segunda chamada. Só quinze garotos desta vez. Todo mundo aqui já ouviu um “não”.' : 'O Estádio Municipal parece maior por dentro. Setenta garotos, setenta números colados nas costas. O seu é o 10.');
  if (tarde) { await f('marlene', 'Chegou atrasado. Hoje. Justo hoje.'); V.muda({ rel: { marlene: -8 }, moral: -6 }); }
  if (tem('maeVai')) { await f(null, 'Na arquibancada, a sua mãe segura uma sacola de pão e finge que não está nervosa.' + (tem('paiPensou') ? ' Do lado dela, ainda de uniforme, está o seu pai.' : '')); V.muda({ moral: 5 }); }
  if (s.lesao) { const i = await e('marlene', `Você está mancando. ${s.lesao.n}, não é?`, [{ t: 'É. Mas eu consigo jogar.', ef: { rel: { marlene: 4 }, flag: 'jogouMachucado' }, r: 'Obrigada por falar a verdade. Se doer, levanta a mão.' }, { t: 'Não é nada.', ef: { rel: { marlene: -6 }, flag: 'escondeu' }, r: 'Eu tenho três cirurgias no joelho, menino. Eu sei como é “nada”.' }]); }
  await f('marlene', 'Primeiro um teste da sua posição. Depois, coletivo de verdade. Eu, o Nestor Paiva e mais dois anotamos tudo. Boa sorte.');
  const tipo = VC.futebol.treinoDa(s.at.pos), t = await VC.principal.joga({ modo: tipo, campo: 'estadio', nivel: 42, titulo: 'Peneira: ' + V.TREINOS[tipo].n }); await U().resultadoTreino(tipo, t.nota, null, 'Teste da posição'); V.passa(45);
  const antes = s.moral; await e(null, t.nota >= 65 ? 'Alguém na beira do campo escreveu alguma coisa e sublinhou. Agora é o coletivo.' : 'Você ouve um “hum” na beira do campo. Ainda tem o coletivo.', [{ t: 'Respirar e olhar o campo', ef: { moral: 3, energia: 4 } }, { t: 'Chamar o time e falar alto', ef: { atr: { lid: .5 }, moral: pode('timido') ? -3 : 5, img: 4 } }, { t: 'Combinar uma jogada com o ' + (s.at.pos === 'GOL' ? 'zagueiro' : 'garoto do lado'), ef: { atr: { vis: .3 }, moral: 3 }, faz: () => { s.flags.combinou = 1; } }]);
  const j = await VC.principal.joga({ modo: 'partida', campo: 'estadio', nivel: seg ? 43 : 45, dur: 170, biel: true, titulo: 'Coletivo da peneira', nomes: ['AMARELO', 'AZUL'] }); V.guardaJogo(j, 'Peneira'); s.energia = Math.max(8, s.energia - 28); s.fadiga = Math.min(100, s.fadiga + 24); await U().resultadoJogo(j, 'Peneira'); V.passa(150);
  const pj = VC.clamp((j.nota - 4) / 4.6 * 100, 0, 100), p = { jogo: Math.round(pj), teste: Math.round(t.nota), confianca: Math.round(s.rel.marlene), corpo: Math.round(VC.clamp((s.attrs.vel + s.attrs.res + s.attrs.ace) / 3 * 1.35 + (s.lesao ? -20 : 0), 0, 100)), olheiro: Math.round(VC.clamp(s.rel.nestor * 1.3 + s.rep, 0, 100)) };
  p.total = Math.round(p.jogo * .5 + p.teste * .2 + p.confianca * .13 + p.corpo * .1 + p.olheiro * .07); s.avaliacao = p; VC.save.gravar(s);
  await f(null, 'Quatro da tarde. A Marlene cola uma folha no vidro da bilheteria. Setenta garotos correm. Você vai andando.'); await U().avaliacao(p); await H.veredito(p, j);
};
H.veredito = async (p, j) => {
  const s = S(), seg = s.tentativa > 1; s.pendente = 'veredito';
  if (p.total >= 56) {
    await f('marlene', `${ap()}. Está na lista. Não precisa conferir de novo, eu mesma escrevi.`); V.muda({ moral: 25, rep: 10, diario: 'PASSOU na peneira.', post: ['Rádio Araçá', `${ap()} é aprovado na peneira do Municipal!`, 1] });
    if (tem('coxinha')) await f('biel', s.stats.notas.at(-1).nota >= 6.6 ? 'Tá bom, tá bom. Você jogou mais. Com catupiry?' : 'Eu joguei mais e você passou. O mundo é injusto. Paga a coxinha.');
    return H.propostas(p);
  }
  if (p.total >= 45 && !seg) { await f('marlene', 'Seu nome não está na lista. Mas está no meu caderno, com um ponto de interrogação.'); V.muda({ moral: -10, diario: 'Ficou em observação depois da peneira.' }); return segundaChance('Domingo que vem tem segunda chamada. Quinze garotos. É o que eu posso fazer por você.'); }
  await f('marlene', seg ? 'Não deu. Eu queria muito te dizer outra coisa.' : 'Seu nome não está na lista. Sinto muito.'); V.muda({ moral: -22, rep: -3, diario: seg ? 'Reprovado também na segunda chamada.' : 'Reprovado na peneira.' });
  if (!seg) { const q = ['tonho', 'biel', 'marlene'].filter(k => rel(k) >= { tonho: 48, biel: 66, marlene: 52 }[k])[0]; if (q) { await f(q, { tonho: 'Eu fui lá falar com a moça. Contei do que eu vi no campinho. Ela deixou você voltar domingo que vem.', biel: 'Eu passei. E falei para a Marlene que você jogou com o pé doendo. Era mentira, me desculpa. Mas ela vai te dar outra chance.', marlene: 'Olha para mim. A semana inteira você trabalhou direito. Um dia ruim não apaga isso.' }[q]); return segundaChance('Uma chance. A última. Domingo que vem, nove horas.'); } }
  return H.fim('reprovado');
};
const segundaChance = async txt => { const s = S(); s.pendente = null; const i = await e('marlene', txt, [{ t: 'Eu volto. E volto melhor.', ef: { moral: 14, atr: { men: .6 }, diario: 'Aceitou a segunda chamada.' }, r: 'Segunda-feira, oito horas. Você sabe onde.' }, { t: 'Acho que o futebol acaba aqui para mim.', nota: 'Encerra a carreira', ef: {}, r: 'Respeito. Decidir parar também exige coragem.' }]); if (i === 1) return H.fim('desistiu'); s.tentativa = 2; s.peneira = s.dia + 7; VC.save.gravar(s); U().toast('Você tem mais sete dias. A segunda chamada é no próximo domingo.'); };

// ---------- Propostas ----------
H.propostas = async p => {
  const s = S(), L = []; s.pendente = 'propostas'; const boa = p.total, helena = tem('helenaOk'), regis = tem('regisAssinou');
  const pin = { clube: 'pinhal', ajuda: Math.round((450 + (boa - 56) * 14 + (helena ? 90 : 0)) / 10) * 10, anos: 2, casa: 'Mora com a família', escola: 'Horário livre para a escola' };
  L.push(pin); const lit = boa >= 74 && s.rel.nestor >= 26;
  if (lit) { L.push({ clube: 'litoral', ajuda: Math.round((1100 + (boa - 74) * 26 + (helena ? 220 : 0)) / 10) * 10, anos: 3, casa: 'Alojamento em Porto Marlim', escola: s.escola.pres >= 3 ? 'Escola parceira, boletim aprovado' : 'Vaga condicionada a recuperar as faltas' }); await f('nestor', s.escola.pres >= 3 ? 'O Litoral quer você. Vi o boletim também. O pacote inteiro interessa.' : 'O Litoral quer você. A escola me preocupou, então tem uma condição no papel. Leia.'); }
  if (regis) await f('regis', 'Parabéns, campeão! Lembra do papel? Trinta por cento de tudo por três anos. E o meu voto é no Litoral, claro.'); else if (helena) await f('helena', 'Li as propostas com a sua mãe. Consegui melhorar a ajuda de custo. A escolha é de vocês, não minha.');
  let ok = null; let tentou = false;
  while (!ok) {
    const r = await U().contratos(L, { regis, helena, tentou });
    if (r.acao === 'pedir') { tentou = true; const o = L[r.i], ch = .4 + s.rep / 200 + (helena ? .2 : 0) - (pode('humilde') ? .1 : 0) + (boa - 60) / 150; if (VC.rnd() < ch) { o.ajuda = Math.round(o.ajuda * 1.18 / 10) * 10; await f(null, `O ${D.CLUBES[o.clube].n} aceitou melhorar: ${VC.reais(o.ajuda)} por mês.`); V.diario('Negociou e conseguiu uma ajuda de custo maior.'); } else if (VC.rnd() < .22 && L.length > 1) { L.splice(r.i, 1); await f(null, `O ${D.CLUBES[o.clube].n} achou exagerado e retirou a proposta.`); V.diario(`Pediu demais e perdeu a proposta do ${D.CLUBES[o.clube].n}.`); } else await f(null, 'Não teve acordo. A proposta continua como estava.'); continue; }
    if (r.acao === 'recusar') { const i = await e('mae', 'Recusar tudo? Tem certeza, filho? Não existe outra na gaveta.', [{ t: 'Quero ver de novo.', ef: {} }, { t: 'Tenho. Não quero essa vida.', nota: 'Encerra a carreira', ef: {}, r: 'Então vamos para casa. A gente recomeça amanhã.' }]); if (i === 1) return H.fim('desistiu'); continue; }
    const o = L[r.i]; await f('mae', o.clube === 'litoral' ? 'Porto Marlim. São quatro horas de ônibus. Eu contei.' : 'Pinhal Alto. Dá para ver o CT da porta da padaria.');
    if (rel('mae') < 38) { const i = await e('mae', 'Sem a minha assinatura isso não vale. E, sendo sincera, essa semana você me deixou com medo.', [{ t: 'Eu prometo não largar a escola. Pode me cobrar.', ef: { rel: { mae: 12 }, flag: 'prometeuEscola', diario: 'Precisou reconquistar a mãe para ela assinar.' }, r: 'Vou cobrar por escrito, se precisar.' }, { t: 'Assina logo, mãe!', ef: { rel: { mae: -8 }, img: 6 }, r: 'Assim, não. Quando você quiser conversar, eu estou aqui.' }]); if (i === 1) continue; }
    ok = o;
  }
  s.contrato = { ...ok, dia: s.dia, comissao: regis ? 30 : 0, agente: regis ? 'Régis Falcão' : helena ? 'Helena Prado' : null }; if (regis) s.contrato.ajuda = Math.round(ok.ajuda * .7); s.fase = 'base'; s.pendente = null; VC.temporada.cria(false); s.clubes = [{ clube: ok.clube, desde: s.dia }]; const N = D.CLUBES[ok.clube].n;
  V.muda({ rep: ok.clube === 'litoral' ? 12 : 6, moral: 10, diario: `Assinou com o ${N}: ${VC.reais(s.contrato.ajuda)} por mês${regis ? ', já descontados 30% de Régis' : ''}.`, post: [N, `Bem-vindo, ${ap()}! Mais um talento na nossa base.`, 1] }); await f('mae', 'Assinei. Agora vai ser jogador. Mas antes passa em casa, que o bolo está no forno.');
  await U().capitulo(); VC.save.gravar(s);
};
H.perdeuHora = async () => { const s = S(); delete s.flags.perdeuHora; s.flags['peneira' + s.tentativa] = s.dia; await f(null, 'Domingo passou. A peneira também, e você não estava lá.'); V.diario('Não apareceu na peneira.'); V.muda({ moral: -20, rel: { marlene: -15, mae: -5 } }); if (s.tentativa === 1 && (rel('tonho') >= 45 || rel('biel') >= 60)) { await f(rel('tonho') >= 45 ? 'tonho' : 'biel', 'Eu inventei uma história comprida para a Marlene. Ela não acreditou, mas deixou você tentar na segunda chamada.'); return segundaChance('Não quero saber o motivo. Domingo que vem, nove horas. É a última.'); } await H.fim('faltou'); };
H.retoma = async () => { const s = S(); if (s.flags.perdeuHora) return H.perdeuHora(); if (s.pendente === 'veredito' && s.avaliacao) return H.veredito(s.avaliacao); if (s.pendente === 'propostas') return H.propostas(s.avaliacao); if (s.pendente === 'temporada') return VC.temporada.fim(); };
H.fim = async tipo => {
  const s = S(); s.pendente = null; const esc = s.escola.pres > s.escola.falta, fam = s.rel.mae > 60; let t, x;
  if (esc && s.attrs.vis > 48) [t, x] = ['O professor', 'Dez anos depois, você apita na quadra da mesma escola. No fim da aula, um menino pergunta se você já jogou. Você sorri e pega uma bola.']; else if (fam) [t, x] = ['Padaria Craque da Vila', 'A placa nova saiu cara, mas ficou bonita. Aos domingos a fila dobra a esquina, e o time da rua joga com o nome da padaria na camisa.']; else if (s.rel.tonho > 52) [t, x] = ['O banco do Campo da Vila', 'Você e Seu Tonho montaram uma escolinha. Quarenta crianças, seis bolas. Este ano uma delas passou na peneira.']; else [t, x] = ['Camisa 10 da várzea', 'O futebol profissional não veio. Mas todo domingo, no campo de terra, tem gente que chega cedo só para ver você jogar.'];
  s.fase = 'fim'; s.fim = { tipo, t, x, dia: s.dia }; V.diario('A carreira terminou: ' + t + '.'); VC.save.gravar(s); await U().final(s.fim); VC.principal.titulo();
};

// ---------- Acontecimentos inesperados na rua ----------
H.acaso = async () => {
  const s = S(), v = (s.vistos ||= []), L = [
    ['carteira', async () => e(null, 'Tem uma carteira caída na calçada. Dentro, R$ 90 e a foto de um bebê.', [{ t: 'Procurar o dono', ef: {}, faz: () => { s.tar = 'carteira'; } }, { t: 'Ficar com o dinheiro', ef: { din: 90, moral: -8, img: 6, flag: 'carteira', diario: 'Ficou com o dinheiro de uma carteira perdida.' }, r: 'Noventa reais. A foto do bebê você deixou no muro.' }])],
    ['menino', async () => e(null, 'Um menino de uns sete anos para na sua frente com uma bola murcha: “Moço, você joga? Me ensina uma embaixadinha?”', [{ t: 'Mostrar para ele', ef: {}, faz: () => { s.tar = 'menino'; } }, { t: 'Hoje não dá, campeão', ef: { moral: -1 }, r: '“Tá bom”, ele diz, e continua tentando sozinho.' }])],
    ['desafio', async () => { const i = await e(null, 'Uns garotos mais velhos na esquina: “É você que vai na peneira? Aposto vinte reais que não me dribla.”', [{ t: 'Aceitar', nota: 'Você joga o um contra um. Precisa de nota 50', ef: { passa: 10 } }, { t: 'Seguir andando', ef: { atr: { dis: .2 } }, r: 'Eles riem. Você já esqueceu na esquina seguinte.' }]); if (i === 0) { const r = await VC.principal.joga({ modo: 'duelo', campo: 'varzea', nivel: 44, titulo: 'Desafio na esquina' }); if (r.nota >= 50) { await f(null, 'Caneta. A rua inteira gritou.'); V.muda({ din: 20, rep: 3, moral: 8, img: 4, post: ['Vila FC da Zoeira', 'CANETA NA ESQUINA DA PADARIA. Quem viu, viu.', 1] }); } else { await f(null, 'Ele tomou a bola e ainda deixou o pé.'); V.muda({ din: -Math.min(20, s.din), moral: -6, fadiga: 10 }); } } }],
    ['jornal', async () => e(null, 'Uma estudante de jornalismo grava um vídeo sobre a peneira: “Posso te fazer uma pergunta? Quem é você em uma frase?”', [{ t: 'O filho da Rosana, da padaria.', ef: { rel: { mae: 6 }, rep: 3, img: -7, post: ['Araçá em Foco', '“Sou o filho da Rosana, da padaria.” Conheça quem sonha com a peneira.', 1] } }, { t: 'O próximo camisa 10 do Brasil.', ef: { rep: 6, img: 9, rel: { marlene: -3 }, post: ['Araçá em Foco', '“Sou o próximo camisa 10 do Brasil.” Tem garoto confiante na peneira!', 0] } }, { t: 'Prefiro não gravar.', ef: { atr: { cnc: .3 } } }])],
    ['vizinha', async () => e(null, 'Dona Neide, 78 anos, tenta subir a rua com quatro sacolas.', [{ t: 'Carregar as sacolas até a casa dela', ef: {}, faz: () => { s.tar = 'sacolas'; } }, { t: 'Fingir que não viu', ef: { moral: -4, rel: { mae: -3 } }, r: 'Cidade pequena. Sua mãe já soube antes do jantar.' }])]
  ].filter(q => !v.includes(q[0])); if (!L.length) return; const q = VC.um(L); v.push(q[0]); s.hoje.acaso = 1; await q[1](); const k = s.tar; delete s.tar; const T = VC.tarefas;
  if (k === 'carteira') { if (await T.carteira()) V.muda({ rep: 4, moral: 6, passa: 40, img: -5, diario: 'Achou uma carteira e devolveu ao dono.', post: ['Dona Neide', 'O menino da padaria devolveu a carteira do meu genro com tudo dentro. Guardem esse nome.', 1] }); else V.muda({ passa: 20, diario: 'Deixou a carteira perdida na recepção da clínica.' }); }
  if (k === 'menino') { const n = await T.menino(); V.muda({ moral: 5 + Math.round(n * 5), rep: 1 + n, passa: 20, energia: -3, atr: { con: .1 + n * .15 }, diario: 'Ensinou embaixadinha para um menino da rua.' }); }
  if (k === 'sacolas') { if (await T.sacolas()) V.muda({ passa: 25, moral: 5, fome: 14, rel: { mae: 4 }, rep: 1, diario: 'Ajudou Dona Neide com as compras.' }); else V.muda({ moral: -3, passa: 10 }); }
};
})();
