#ifndef USERMANAGER_HPP
#define USERMANAGER_HPP

#include <string>

class DbContext;

class UserManager {
public:
    explicit UserManager(DbContext& dbContext);

    bool login(const std::string& username,
               const std::string& password,
               std::string& out_id_user);

    bool registerUser(const std::string& username,
                      const std::string& password,
                      std::string& out_id_user);

private:
    DbContext& m_db;
};

#endif
