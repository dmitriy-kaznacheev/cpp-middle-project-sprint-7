FROM ubuntu@sha256:79efa276fdefa2ee3911db29b0608f8c0561c347ec3f4d4139980d43b168d991

# Update the package database and install required tools
RUN apt update
RUN apt install -y python3 python3-pip pipx git less vim \
    sudo cmake make g++-15 libjemalloc-dev clang-format clangd-19 \
    gnuplot net-tools libasio-dev libboost-all-dev libgtest-dev \
    netcat-traditional wget

# Update  gcc/g++ version to the latest ones
RUN ln -fs /usr/bin/g++-15 /usr/bin/g++
RUN ln -fs /usr/bin/gcc-15 /usr/bin/gcc

# Add an 'ubuntu' user to sudoers
RUN echo "ubuntu ALL=(ALL) NOPASSWD: ALL" >> /etc/sudoers.d/ubuntu \
    && chmod 0440 /etc/sudoers.d/ubuntu

# Switch to the 'ubuntu' user
USER ubuntu

RUN git config --global core.editor code

# Set the default command
CMD ["/bin/bash"]
