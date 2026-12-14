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


## 🐳 **Instalação do Docker**

Para executar o **Sistema de Estoque com SQLite** utilizando Docker, é necessário instalar e configurar o Docker em sua máquina.

### 📌 **1. Instalação no Windows**

Para usuários do Windows, recomendamos o **Docker Desktop**.

#### **1.1. Acessar o site oficial**

Acesse o site oficial:

🔗 **[Download do Docker Desktop](https://www.docker.com/products/docker-desktop/)**

![Site oficial do Docker](imagens/docker/01-site-docker.png)

#### **1.2. Baixar o instalador**

Clique em **Download Docker Desktop** e aguarde o download.

![Download do Docker](imagens/docker/02-download-docker.png)

#### **1.3. Instalar o Docker Desktop**

Execute o instalador e siga as instruções.

- Mantenha habilitada a opção **WSL 2**.
- Aguarde a instalação.
- Reinicie o computador, se solicitado.

![Instalação do Docker](imagens/docker/03-instalacao.png)

#### **1.4. Iniciar o Docker Desktop**

1. Abra o **Docker Desktop**.
2. Aguarde a inicialização.
3. Verifique se está em execução.

![Docker Desktop em execução](imagens/docker/04-docker-desktop.png)

> **Importante:** caso o WSL 2 não esteja instalado, execute no PowerShell como administrador:

```powershell
wsl --install
```

---

### 🐧 **2. Instalação no Linux (Ubuntu)**

#### **2.1. Atualizar os pacotes**

```bash
sudo apt update
sudo apt upgrade -y
```

#### **2.2. Instalar dependências**

```bash
sudo apt install ca-certificates curl -y
```

#### **2.3. Adicionar a chave oficial do Docker**

```bash
sudo install -m 0755 -d /etc/apt/keyrings

sudo curl -fsSL https://download.docker.com/linux/ubuntu/gpg \
-o /etc/apt/keyrings/docker.asc

sudo chmod a+r /etc/apt/keyrings/docker.asc
```

#### **2.4. Adicionar o repositório oficial**

```bash
echo \
"deb [arch=$(dpkg --print-architecture) signed-by=/etc/apt/keyrings/docker.asc] https://download.docker.com/linux/ubuntu \
(./etc/os-release&&echo"{UBUNTU_CODENAME:-$VERSION_CODENAME}") stable" | \
sudo tee /etc/apt/sources.list.d/docker.list > /dev/null
```

#### **2.5. Instalar o Docker Engine**

```bash
sudo apt update

sudo apt install docker-ce docker-ce-cli containerd.io docker-buildx-plugin docker-compose-plugin -y
```

#### **2.6. Testar a instalação**

```bash
sudo docker run hello-world
```

---

### ✅ **3. Verificar a instalação**

Execute:

```bash
docker --version
```

Em seguida:

```bash
docker run hello-world
```

![Docker funcionando corretamente](imagens/docker/05-docker-funcionando.png)

---

### 🎉 **4. Instalação concluída!**

Pronto! Agora o Docker está instalado e preparado para executar o **Sistema de Estoque com SQLite**.

**Próximo passo:** acesse a seção [Executar com Docker (RFN07)](#executar-com-docker-rfn07).

---

### 📚 **Documentação oficial**

- **[Docker Desktop — Documentação oficial](https://docs.docker.com/desktop/)**
- **[Docker Engine — Instalação no Ubuntu](https://docs.docker.com/engine/install/ubuntu/)**
- **[WSL — Documentação da Microsoft](https://learn.microsoft.com/pt-br/windows/wsl/)**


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
