class ProcessNetworkCollector {
public:
  explicit ProcessNetworkCollector(Paths paths) : paths_(std::move(paths)) {}

  void Collect(std::ostream &output, bool reset) {
    if (reset) {
      totals_.clear();
      previous_.clear();
      sampled_at_ = {};
    }
    output << "schema\tactivity-process-network\t1\n";
    const auto now = Clock::now();
    const auto deadline = now + std::chrono::milliseconds(150);
    Sockets current;
    std::unordered_map<unsigned int, Traffic> processes;
    if (paths_.proc != "/proc" || !ReadSockets(current, deadline) ||
        !FindOwners(current, processes, deadline)) {
      previous_.clear();
      sampled_at_ = {};
      output << "status\tunavailable\n";
      return;
    }

    const double seconds = std::chrono::duration<double>(now - sampled_at_).count();
    const bool ready = sampled_at_ != Clock::time_point{} && seconds > 0 && seconds <= 35;
    for (const auto &[cookie, socket] : current) {
      if (!socket.owner.pid)
        continue;
      auto &process = processes.at(socket.owner.pid);
      process.has_socket = true;
      if (!ready)
        continue;
      const auto before = previous_.find(cookie);
      if (before == previous_.end()) {
        // A connection absent from the preceding dump began inside this interval.
        process.received += socket.received;
        process.sent += socket.sent;
      } else if (before->second.owner == socket.owner &&
                 socket.received >= before->second.received && socket.sent >= before->second.sent) {
        process.received += socket.received - before->second.received;
        process.sent += socket.sent - before->second.sent;
      }
    }

    output << "status\t" << (ready ? "ready" : "baseline") << '\n';
    for (auto it = processes.begin(); it != processes.end();) {
      auto &[pid, process] = *it;
      const auto before = totals_.find(pid);
      const bool seen = before != totals_.end() && before->second.start == process.start;
      if (!process.has_socket && !seen) {
        it = processes.erase(it);
        continue;
      }
      const double received = process.received;
      const double sent = process.sent;
      if (seen) {
        process.received += before->second.received;
        process.sent += before->second.sent;
      }
      const bool rate_known = ready && process.fds_read;
      output << "process-network\t" << pid << '\t' << process.start << '\t'
             << (rate_known ? received / seconds : -1) << '\t'
             << (rate_known ? sent / seconds : -1) << '\t'
             << process.received << '\t' << process.sent << '\n';
      ++it;
    }
    previous_ = std::move(current);
    totals_ = std::move(processes);
    sampled_at_ = now;
  }

private:
  static constexpr std::size_t kSocketLimit = 16384;
  static constexpr std::size_t kProcessLimit = 2048;

  struct Owner {
    unsigned int pid = 0;
    std::uint64_t start = 0;
    bool operator==(const Owner &other) const { return pid == other.pid && start == other.start; }
  };
  struct Socket {
    unsigned int inode;
    std::uint64_t received;
    std::uint64_t sent;
    Owner owner{};
  };
  struct Traffic {
    std::uint64_t start;
    std::uint64_t received = 0;
    std::uint64_t sent = 0;
    bool fds_read = false;
    bool has_socket = false;
  };
  using Sockets = std::unordered_map<std::uint64_t, Socket>;

  Paths paths_;
  Sockets previous_;
  std::unordered_map<unsigned int, Traffic> totals_;
  Clock::time_point sampled_at_{};

  static bool ReadSocket(const nlmsghdr *header, Sockets &sockets) {
    if (header->nlmsg_type != SOCK_DIAG_BY_FAMILY || NLMSG_PAYLOAD(header, 0) < sizeof(inet_diag_msg))
      return false;
    const auto *diag = static_cast<const inet_diag_msg *>(NLMSG_DATA(header));
    // Listeners and time-wait entries do not have usable data counters.
    constexpr unsigned int tcp_listen = 10, tcp_time_wait = 6;
    if (diag->idiag_state == tcp_listen || diag->idiag_state == tcp_time_wait)
      return true;
    int size = NLMSG_PAYLOAD(header, sizeof(*diag));
    for (const auto *attr = reinterpret_cast<const rtattr *>(diag + 1);
         RTA_OK(attr, size); attr = RTA_NEXT(attr, size)) {
      if (attr->rta_type != INET_DIAG_INFO ||
          RTA_PAYLOAD(attr) < offsetof(tcp_info, tcpi_bytes_sent) + sizeof(std::uint64_t))
        continue;
      tcp_info info{};
      std::memcpy(&info, RTA_DATA(attr), std::min(sizeof(info), std::size_t(RTA_PAYLOAD(attr))));
      const auto cookie = (std::uint64_t(diag->id.idiag_cookie[1]) << 32) | diag->id.idiag_cookie[0];
      if (sockets.size() >= kSocketLimit || cookie == UINT64_MAX)
        return false;
      // TCP_INFO counts retransmissions in bytes_sent. Count each payload byte once.
      sockets.try_emplace(cookie, Socket{diag->idiag_inode, info.tcpi_bytes_received,
          info.tcpi_bytes_sent - std::min(info.tcpi_bytes_sent, info.tcpi_bytes_retrans)});
      break;
    }
    return true;
  }

  static bool DumpFamily(int fd, std::uint8_t family, Sockets &sockets, Clock::time_point deadline) {
    struct {
      nlmsghdr header;
      inet_diag_req_v2 request;
    } message{};
    message.header.nlmsg_len = sizeof(message);
    message.header.nlmsg_type = SOCK_DIAG_BY_FAMILY;
    message.header.nlmsg_flags = NLM_F_REQUEST | NLM_F_DUMP;
    message.header.nlmsg_seq = family;
    message.request.sdiag_family = family;
    message.request.sdiag_protocol = IPPROTO_TCP;
    message.request.idiag_ext = 1 << (INET_DIAG_INFO - 1);
    message.request.idiag_states = UINT32_MAX;
    sockaddr_nl kernel{};
    kernel.nl_family = AF_NETLINK;
    if (sendto(fd, &message, sizeof(message), 0, reinterpret_cast<sockaddr *>(&kernel),
               sizeof(kernel)) != static_cast<ssize_t>(sizeof(message)))
      return false;

    alignas(nlmsghdr) std::array<char, 32768> buffer;
    while (Clock::now() < deadline) {
      pollfd input{fd, POLLIN, 0};
      const auto ms = std::chrono::ceil<std::chrono::milliseconds>(deadline - Clock::now()).count();
      if (ms <= 0)
        return false;
      const int status = poll(&input, 1, static_cast<int>(ms));
      if (status < 0 && errno == EINTR)
        continue;
      if (status <= 0 || !(input.revents & POLLIN))
        return false;
      sockaddr_nl sender{};
      socklen_t sender_size = sizeof(sender);
      const auto bytes = recvfrom(fd, buffer.data(), buffer.size(), MSG_TRUNC,
                                  reinterpret_cast<sockaddr *>(&sender), &sender_size);
      if (bytes < 0 && (errno == EINTR || errno == EAGAIN))
        continue;
      if (bytes <= 0 || bytes > static_cast<ssize_t>(buffer.size()) || sender.nl_pid != 0)
        return false;
      int size = static_cast<int>(bytes);
      for (const auto *header = reinterpret_cast<const nlmsghdr *>(buffer.data());
           NLMSG_OK(header, size); header = NLMSG_NEXT(header, size)) {
        if (header->nlmsg_seq != family || (header->nlmsg_flags & NLM_F_DUMP_INTR))
          return false;
        if (header->nlmsg_type == NLMSG_DONE) {
          int error = 0;
          if (NLMSG_PAYLOAD(header, 0) >= sizeof(error))
            std::memcpy(&error, NLMSG_DATA(header), sizeof(error));
          return error == 0;
        }
        if (header->nlmsg_type == NLMSG_ERROR && family == AF_INET6 &&
            NLMSG_PAYLOAD(header, 0) >= sizeof(nlmsgerr)) {
          const auto *error = static_cast<const nlmsgerr *>(NLMSG_DATA(header));
          return error->error == -EAFNOSUPPORT || error->error == -EPROTONOSUPPORT;
        }
        if (!ReadSocket(header, sockets))
          return false;
      }
      if (size != 0)
        return false;
    }
    return false;
  }

  static bool ReadSockets(Sockets &sockets, Clock::time_point deadline) {
    const int fd = socket(AF_NETLINK, SOCK_RAW | SOCK_CLOEXEC | SOCK_NONBLOCK, NETLINK_SOCK_DIAG);
    if (fd < 0)
      return false;
    const bool ok = DumpFamily(fd, AF_INET, sockets, deadline) &&
                    DumpFamily(fd, AF_INET6, sockets, deadline);
    close(fd);
    return ok;
  }

  static bool FindProcessSockets(const std::string &path,
      const std::unordered_map<unsigned int, Socket *> &inodes,
      std::unordered_set<Socket *> &found, Clock::time_point deadline) {
    if (inodes.empty())
      return true;
    DIR *directory = opendir(Join(path, "fd").c_str());
    if (!directory)
      return false;
    bool complete = false;
    while (Clock::now() < deadline) {
      errno = 0;
      const auto *entry = readdir(directory);
      if (!entry) {
        complete = errno == 0;
        break;
      }
      if (entry->d_name[0] == '.')
        continue;
      std::array<char, 64> target;
      const auto size = readlinkat(dirfd(directory), entry->d_name, target.data(), target.size());
      if (size < 0 && (errno == EACCES || errno == EPERM))
        break;
      if (size <= 9 || size >= static_cast<ssize_t>(target.size()))
        continue;
      std::string_view name(target.data(), size);
      if (!StartsWith(name, "socket:[") || name.back() != ']')
        continue;
      const auto inode = ParseUnsigned(name.substr(8, name.size() - 9));
      if (!inode || *inode > UINT_MAX)
        continue;
      const auto match = inodes.find(static_cast<unsigned int>(*inode));
      if (match != inodes.end())
        found.insert(match->second);
    }
    closedir(directory);
    if (!complete)
      found.clear();
    return complete;
  }

  bool FindOwners(Sockets &sockets, std::unordered_map<unsigned int, Traffic> &processes,
                  Clock::time_point deadline) const {
    std::unordered_map<unsigned int, Socket *> inodes;
    for (auto &[cookie, socket] : sockets) {
      if (!socket.inode)
        continue;
      auto [match, inserted] = inodes.try_emplace(socket.inode, &socket);
      if (!inserted)
        match->second = nullptr; // The inode was reused during the two dumps.
    }
    DIR *proc = opendir(paths_.proc.c_str());
    if (!proc)
      return false;

    std::unordered_set<Socket *> shared;
    std::unordered_set<Socket *> found;
    while (Clock::now() < deadline && processes.size() < kProcessLimit) {
      const auto *entry = readdir(proc);
      if (!entry)
        break;
      const auto value = ParseUnsigned(entry->d_name);
      if (!value || !*value || *value > UINT_MAX)
        continue;
      const auto pid = static_cast<unsigned int>(*value);
      const auto path = Join(paths_.proc, entry->d_name);
      struct stat status{};
      if (fstatat(dirfd(proc), entry->d_name, &status, AT_SYMLINK_NOFOLLOW) != 0 ||
          status.st_uid != geteuid())
        continue;
      const auto start = ProcessStartTicks(paths_, pid);
      if (!start)
        continue;
      found.clear();
      const bool fds_read = FindProcessSockets(path, inodes, found, deadline);
      const auto previous = totals_.find(pid);
      if (found.empty() && (previous == totals_.end() || previous->second.start != *start))
        continue;
      if (ProcessStartTicks(paths_, pid) != start)
        continue;
      processes.try_emplace(pid, Traffic{*start, 0, 0, fds_read});
      for (auto *socket : found) {
        if (!socket || shared.count(socket))
          continue;
        if (!socket->owner.pid) {
          socket->owner = {pid, *start};
        } else {
          // A socket with several process owners cannot be charged to any one of them.
          socket->owner = {};
          shared.insert(socket);
        }
      }
    }
    closedir(proc);
    return Clock::now() < deadline && processes.size() < kProcessLimit;
  }
};
