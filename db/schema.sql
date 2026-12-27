CREATE TABLE IF NOT EXISTS schema_version (
    version INT UNSIGNED NOT NULL PRIMARY KEY,
    installiert_am DATETIME NOT NULL
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS projekt (
    id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
    name VARCHAR(200) NOT NULL,
    dauer_stunden DECIMAL(6,2) NOT NULL,
    endtermin_spaetest DATE NOT NULL,
    status ENUM('geplant','aktiv','abgeschlossen','vorzeitig beendet','abgebrochen') NOT NULL DEFAULT 'geplant',
    erstellt_am DATETIME NOT NULL
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS taetigkeit (
    id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
    projekt_id INT UNSIGNED NOT NULL,
    name VARCHAR(200) NOT NULL,
    geplante_stunden DECIMAL(6,2) NOT NULL,
    FOREIGN KEY (projekt_id) REFERENCES projekt(id)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS zeiterfassung (
    id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
    taetigkeit_id INT UNSIGNED NOT NULL,
    art ENUM('timer','manuell','kalenderblock') NOT NULL,
    beginn DATETIME NOT NULL,
    ende DATETIME NULL,
    FOREIGN KEY (taetigkeit_id) REFERENCES taetigkeit(id)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS block (
    id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
    taetigkeit_id INT UNSIGNED NOT NULL,
    beginn DATETIME NOT NULL,
    ende DATETIME NOT NULL,
    typ ENUM('geplant','erfasst') NOT NULL,
    fixiert BOOLEAN NOT NULL DEFAULT FALSE,
    FOREIGN KEY (taetigkeit_id) REFERENCES taetigkeit(id)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS arbeitszeitfenster (
    id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
    wochentag TINYINT NOT NULL,
    beginn TIME NOT NULL,
    ende TIME NOT NULL
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS abwesenheit (
    id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
    art ENUM('urlaub','feiertag','sonstige') NOT NULL,
    von DATETIME NOT NULL,
    bis DATETIME NOT NULL
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS pufferprotokoll (
    id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
    projekt_id INT UNSIGNED NOT NULL,
    zeitstempel DATETIME NOT NULL,
    dauer_stunden DECIMAL(6,2) NOT NULL,
    endtermin DATE NOT NULL,
    berechnetes_ende DATETIME NOT NULL,
    puffer_stunden DECIMAL(6,2) NOT NULL,
    FOREIGN KEY (projekt_id) REFERENCES projekt(id)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS ereignisprotokoll (
    id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
    zeitstempel DATETIME NOT NULL,
    quelle VARCHAR(50) NOT NULL,
    ereignis VARCHAR(200) NOT NULL,
    detail TEXT NULL
) ENGINE=InnoDB;

INSERT INTO schema_version (version, installiert_am)
SELECT 1, NOW()
WHERE NOT EXISTS (SELECT 1 FROM schema_version WHERE version = 1);
