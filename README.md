📦 Gerenciador de Estoque em C

Um sistema de gerenciamento de estoque desenvolvido em linguagem C, com persistência de dados em SQLite e execução em ambiente Docker.
O projeto permite realizar o gerenciamento completo de produtos por meio de operações CRUD, além de gerar relatórios com o histórico dos últimos produtos cadastrados e excluídos.

🚀 Funcionalidades

Create: Cadastro de novos produtos no estoque.

Read: Consulta e listagem dos produtos cadastrados.

Update: Atualização das informações dos produtos.

Delete: Exclusão de produtos do estoque.

Relatórios: Emissão de relatórios dos últimos produtos criados e excluídos.

Persistência de dados: Armazenamento das informações utilizando SQLite.

Containerização: Ambiente de execução configurado com Docker.

🛠️ Tecnologias utilizadas

C: Linguagem principal utilizada no desenvolvimento.

SQLite: Banco de dados relacional para armazenamento das informações.

Docker: Containerização da aplicação, proporcionando um ambiente de execução isolado e padronizado.

📋 Pré-requisitos

Para executar o projeto, é necessário ter instalado: Docker e Git.

Caso queira executar ou modificar o código fora do container, também será necessário um compilador C, como o GCC.

⚙️ Como executar

1. Clone o repositório:
git clone https://github.com/Vinicius-Martinss/Sce-docker.git

2. Entre na pasta do projeto:
cd Sce-docker

3. Construa a imagem Docker:
docker build -t sce-docker .

4. Execute o container:
docker run -it sce-docker

🗄️ Banco de dados

O projeto utiliza o SQLite para armazenar os dados dos produtos.
A utilização de um banco de dados local permite manter as informações persistidas, evitando que os dados sejam perdidos ao encerrar a aplicação, desde que o arquivo do banco esteja armazenado em um volume persistente do Docker.

📊 Relatórios

Além das operações tradicionais de gerenciamento de estoque, o sistema possui uma funcionalidade de relatórios que permite acompanhar:
Os últimos produtos cadastrados.
Os últimos produtos excluídos.
Esses relatórios possibilitam acompanhar as movimentações recentes realizadas no sistema indicando o usuário que fez a ação, contendo data/hora da ação.

🐳 Docker

A aplicação é executada dentro de um container Docker, facilitando sua configuração e execução em diferentes ambientes, sem exigir a instalação manual de todas as dependências na máquina do usuário.

🔄 Metodologia de desenvolvimento

O desenvolvimento do projeto foi conduzido utilizando a metodologia ágil Scrum, com o objetivo de organizar e acompanhar as atividades de forma iterativa e incremental. A aplicação dessa metodologia permitiu dividir o desenvolvimento em etapas, priorizar funcionalidades e acompanhar a evolução do projeto, promovendo maior organização e colaboração durante sua construção.

Entre os princípios aplicados, destacam-se:

- Organização das atividades: divisão das tarefas de desenvolvimento em etapas.

- Priorização: definição das funcionalidades mais importantes, como operações CRUD e geração de relatórios.

- Desenvolvimento incremental: implementação e evolução gradual das funcionalidades.

- Acompanhamento contínuo: monitoramento do progresso e identificação de melhorias.

- Entrega de valor: foco na construção de um sistema funcional e organizado.

🎯 Objetivo do projeto

Este projeto foi desenvolvido com o objetivo de praticar e aprofundar conhecimentos em:

- Programação estruturada com linguagem C.

- Manipulação de dados e operações CRUD.

- Integração de aplicações C com banco de dados SQLite.

- Persistência e gerenciamento de informações.

- Containerização de aplicações utilizando Docker.

👨‍💻 Autores

Desenvolvido por Vinicius Da Silva Martins, Thiago Ferreira Da Silva, Luiz Ribeiro Barros Netto e Antônio Cordeiro de Farias Júnior. 
