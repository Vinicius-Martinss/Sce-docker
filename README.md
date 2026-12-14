# 📦 Gerenciador de Estoque em C

Sistema de gerenciamento de estoque desenvolvido em **linguagem C**, com persistência de dados em **SQLite** e execução em ambiente **Docker**. O projeto permite realizar o controle completo de produtos por meio de operações **CRUD**, além de gerar relatórios de auditoria com o histórico dos últimos produtos cadastrados e excluídos.

---

## 📑 Sumário

- [🚀 Funcionalidades](#-funcionalidades)
- [🛠️ Tecnologias e Arquitetura](#️-tecnologias-e-arquitetura)
- [📋 Pré-requisitos](#-pré-requisitos)
- [⚙️ Como Executar](#️-como-executar)
- [🐳 Guia de Instalação do Docker](#-guia-de-instalação-do-docker)
- [🎯 Objetivo do Projeto](#-objetivo-do-projeto)
- [🔄 Metodologia de Desenvolvimento](#-metodologia-de-desenvolvimento)
- [👨‍💻 Autores](#-autores)

---

## 🚀 Funcionalidades

- **Create (Cadastro):** Adição de novos produtos no estoque.
- **Read (Consulta):** Listagem e visualização dos produtos cadastrados.
- **Update (Atualização):** Edição das informações dos produtos existentes.
- **Delete (Exclusão):** Remoção de produtos do estoque.
- **Relatórios de Movimentação:** Emissão de histórico dos últimos produtos criados e excluídos, registrando **o usuário responsável** e a **data/hora de cada ação**.

---

## 🛠️ Tecnologias e Arquitetura

| Tecnologia | Papel no Projeto |
| :--- | :--- |
| **Linguagem C** | Linguagem principal utilizada na lógica e estruturação do sistema. |
| **SQLite** | Banco de dados relacional local para armazenamento das informações. Quando vinculado a um **volume Docker**, garante que os dados não sejam perdidos ao encerrar ou remover o container. |
| **Docker** | Containerização da aplicação, entregando um ambiente isolado e padronizado sem exigir a instalação manual de dependências na máquina do usuário. |

---

## 📋 Pré-requisitos

- **Obrigatórios:** [Docker](#-guia-de-instalação-do-docker) e **Git**.
- **Opcional:** Um compilador C (como o **GCC**) e bibliotecas do SQLite, caso deseje compilar ou modificar o código localmente fora do container.

---

## ⚙️ Como Executar

Você pode executar o projeto baixando a imagem pronta diretamente do **Docker Hub** ou compilando o código-fonte localmente.

### Opção 1: Via Docker Hub (Mais rápido)

1. **Baixe a imagem oficial para a sua máquina:**
   ```bash
   docker pull viniciusgs7/sce-docker:latest
   ```

2. **Execute o container com volume persistente** (garante que o banco SQLite seja salvo mesmo após fechar o programa):
   ```bash
   docker run -it --rm -v sce_dados:/app/data viniciusgs7/sce-docker:latest
   ```

### Opção 2: A partir do Código-Fonte (Build Local)

1. **Clone o repositório e acesse a pasta do projeto:**
   ```bash
   git clone [https://github.com/Vinicius-Martinss/Sce-docker.git](https://github.com/Vinicius-Martinss/Sce-docker.git)
   cd Sce-docker
   ```

2. **Construa a imagem Docker:**
   ```bash
   docker build -t sce-docker .
   ```

3. **Execute o container:**
   ```bash
   docker run -it --rm -v sce_dados:/app/data sce-docker
   ```

---

## 🐳 Guia de Instalação do Docker

Caso ainda não tenha o Docker instalado em sua máquina, siga as instruções abaixo para o seu sistema operacional.

### 1. Instalação no Windows (Docker Desktop)

#### 1.1. Baixar o instalador
Acesse o site oficial e clique em **Download Docker Desktop**:
- 🔗 **[Download do Docker Desktop](https://www.docker.com/products/docker-desktop/)**

![Site oficial do Docker](imagens/docker/01-site-docker.png)
![Download do Docker](imagens/docker/02-download-docker.png)

#### 1.2. Instalar o Docker Desktop
1. Execute o instalador e siga as instruções na tela.
2. Mantenha habilitada a opção **WSL 2**.
3. Aguarde a conclusão e reinicie o computador, se solicitado.

![Instalação do Docker](imagens/docker/03-instalacao.png)

> **Importante:** Caso o WSL 2 não esteja instalado no Windows, abra o PowerShell como administrador e execute:
> ```powershell
> wsl --install
> ```

#### 1.3. Iniciar o Docker Desktop
1. Abra o **Docker Desktop** e aguarde a inicialização do motor.
2. Verifique se o status indica que o serviço está em execução.

![Docker Desktop em execução](imagens/docker/04-docker-desktop.png)

---

### 2. Instalação no Linux (Ubuntu)

#### 2.1. Atualizar pacotes e instalar dependências
```bash
sudo apt update && sudo apt upgrade -y
sudo apt install ca-certificates curl -y
```

#### 2.2. Adicionar a chave GPG e o repositório oficial do Docker
```bash
sudo install -m 0755 -d /etc/apt/keyrings
sudo curl -fsSL [https://download.docker.com/linux/ubuntu/gpg](https://download.docker.com/linux/ubuntu/gpg) -o /etc/apt/keyrings/docker.asc
sudo chmod a+r /etc/apt/keyrings/docker.asc

echo \
  "deb [arch=$(dpkg --print-architecture) signed-by=/etc/apt/keyrings/docker.asc] [https://download.docker.com/linux/ubuntu](https://download.docker.com/linux/ubuntu) \
  $(. /etc/os-release && echo "${UBUNTU_CODENAME:-$VERSION_CODENAME}") stable" | \
  sudo tee /etc/apt/sources.list.d/docker.list > /dev/null
```

#### 2.3. Instalar o Docker Engine
```bash
sudo apt update
sudo apt install docker-ce docker-ce-cli containerd.io docker-buildx-plugin docker-compose-plugin -y
```

---

### 3. Verificar a Instalação

No terminal (Windows ou Linux), confirme a versão instalada e execute o container de teste:

```bash
docker --version
docker run hello-world
```

![Docker funcionando corretamente](imagens/docker/05-docker-funcionando.png)

> Pronto! Com o Docker funcionando, volte para a seção [⚙️ Como Executar](#️-como-executar) para iniciar o sistema.

### 📚 Documentação Oficial
- **[Docker Desktop — Documentação oficial](https://docs.docker.com/desktop/)**
- **[Docker Engine — Instalação no Ubuntu](https://docs.docker.com/engine/install/ubuntu/)**
- **[WSL — Documentação da Microsoft](https://learn.microsoft.com/pt-br/windows/wsl/)**

---

## 🎯 Objetivo do Projeto

Este projeto foi desenvolvido para praticar e aprofundar conhecimentos em:

- Programação estruturada em linguagem C.
- Manipulação de dados e implementação de operações CRUD.
- Integração de aplicações C com banco de dados relacional (SQLite).
- Persistência e auditoria de registros em ambientes isolados.
- Empacotamento e distribuição de aplicações com Docker.

---

## 🔄 Metodologia de Desenvolvimento

O projeto foi conduzido com a metodologia ágil **Scrum**, permitindo entregas iterativas e incrementais através dos seguintes princípios:

- **Organização das atividades:** Divisão do desenvolvimento em etapas bem definidas.
- **Priorização:** Foco inicial nas funcionalidades centrais (CRUD e relatórios).
- **Desenvolvimento incremental:** Evolução gradual e testável do sistema.
- **Acompanhamento contínuo:** Revisão constante do progresso e identificação de melhorias.
- **Entrega de valor:** Construção de uma aplicação funcional, documentada e portável.

---

## 👨‍💻 Autores

- **Vinicius Da Silva Martins**
- **Thiago Ferreira Da Silva**
- **Luiz Ribeiro Barros Netto**
- **Antônio Cordeiro de Farias Júnior**
