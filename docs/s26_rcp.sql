--
-- PostgreSQL database dump
--

\restrict 6wqBWKjDhJngXTmdcF0mlna0uwy78XhSYsP7WBuSrYlvpJkz4nk6a2liCQ4vdff

-- Dumped from database version 17.6 (Debian 17.6-2.pgdg12+1)
-- Dumped by pg_dump version 17.6

-- Started on 2025-12-27 06:01:21

SET statement_timeout = 0;
SET lock_timeout = 0;
SET idle_in_transaction_session_timeout = 0;
SET transaction_timeout = 0;
SET client_encoding = 'UTF8';
SET standard_conforming_strings = on;
SELECT pg_catalog.set_config('search_path', '', false);
SET check_function_bodies = false;
SET xmloption = content;
SET client_min_messages = warning;
SET row_security = off;

--
-- TOC entry 32 (class 2615 OID 88832)
-- Name: s26_rcp; Type: SCHEMA; Schema: -; Owner: proerp_db_user
--

CREATE SCHEMA s26_rcp;


ALTER SCHEMA s26_rcp OWNER TO proerp_db_user;

--
-- TOC entry 4610 (class 0 OID 0)
-- Dependencies: 32
-- Name: SCHEMA s26_rcp; Type: COMMENT; Schema: -; Owner: proerp_db_user
--

COMMENT ON SCHEMA s26_rcp IS 'Moduł Rejestracji Czasu Pracy (RCP) - identyfikatory, logi, zdjęcia';


SET default_tablespace = '';

SET default_table_access_method = heap;

--
-- TOC entry 770 (class 1259 OID 88834)
-- Name: s26_t01_identyfikatory; Type: TABLE; Schema: s26_rcp; Owner: proerp_db_user
--

CREATE TABLE s26_rcp.s26_t01_identyfikatory (
    id_identyfikatora integer NOT NULL,
    id_pracownika integer NOT NULL,
    kod_pin character varying(20),
    rfid_tag_1 character varying(50),
    rfid_tag_2 character varying(50),
    rfid_tag_3 character varying(50),
    czy_aktywny boolean DEFAULT true NOT NULL,
    uwagi text,
    data_utworzenia timestamp with time zone DEFAULT now(),
    data_modyfikacji timestamp with time zone DEFAULT now(),
    utworzyl character varying(255),
    zmodyfikowal character varying(255)
);


ALTER TABLE s26_rcp.s26_t01_identyfikatory OWNER TO proerp_db_user;

--
-- TOC entry 4611 (class 0 OID 0)
-- Dependencies: 770
-- Name: TABLE s26_t01_identyfikatory; Type: COMMENT; Schema: s26_rcp; Owner: proerp_db_user
--

COMMENT ON TABLE s26_rcp.s26_t01_identyfikatory IS '[s26_t01] Przechowuje kody PIN i numery kart RFID przypisane do pracownika';


--
-- TOC entry 769 (class 1259 OID 88833)
-- Name: s26_t01_identyfikatory_id_identyfikatora_seq; Type: SEQUENCE; Schema: s26_rcp; Owner: proerp_db_user
--

CREATE SEQUENCE s26_rcp.s26_t01_identyfikatory_id_identyfikatora_seq
    AS integer
    START WITH 1
    INCREMENT BY 1
    NO MINVALUE
    NO MAXVALUE
    CACHE 1;


ALTER SEQUENCE s26_rcp.s26_t01_identyfikatory_id_identyfikatora_seq OWNER TO proerp_db_user;

--
-- TOC entry 4612 (class 0 OID 0)
-- Dependencies: 769
-- Name: s26_t01_identyfikatory_id_identyfikatora_seq; Type: SEQUENCE OWNED BY; Schema: s26_rcp; Owner: proerp_db_user
--

ALTER SEQUENCE s26_rcp.s26_t01_identyfikatory_id_identyfikatora_seq OWNED BY s26_rcp.s26_t01_identyfikatory.id_identyfikatora;


--
-- TOC entry 772 (class 1259 OID 88857)
-- Name: s26_t02_rejestr_zdarzen; Type: TABLE; Schema: s26_rcp; Owner: proerp_db_user
--

CREATE TABLE s26_rcp.s26_t02_rejestr_zdarzen (
    id_zdarzenia integer NOT NULL,
    id_pracownika integer,
    data_zdarzenia timestamp with time zone DEFAULT now() NOT NULL,
    typ_zdarzenia character varying(20),
    metoda_weryfikacji character varying(20),
    uzyty_identyfikator character varying(50),
    status_autoryzacji boolean NOT NULL,
    komunikat_bledu character varying(255),
    url_zdjecia character varying(500),
    id_urzadzenia character varying(50),
    data_zapisu timestamp with time zone DEFAULT now(),
    CONSTRAINT s26_t02_rejestr_zdarzen_metoda_weryfikacji_check CHECK (((metoda_weryfikacji)::text = ANY ((ARRAY['RFID'::character varying, 'PIN'::character varying, 'APP'::character varying])::text[]))),
    CONSTRAINT s26_t02_rejestr_zdarzen_typ_zdarzenia_check CHECK (((typ_zdarzenia)::text = ANY ((ARRAY['WEJSCIE'::character varying, 'WYJSCIE'::character varying, 'NIEZNANY'::character varying])::text[])))
);


ALTER TABLE s26_rcp.s26_t02_rejestr_zdarzen OWNER TO proerp_db_user;

--
-- TOC entry 4613 (class 0 OID 0)
-- Dependencies: 772
-- Name: TABLE s26_t02_rejestr_zdarzen; Type: COMMENT; Schema: s26_rcp; Owner: proerp_db_user
--

COMMENT ON TABLE s26_rcp.s26_t02_rejestr_zdarzen IS '[s26_t02] Logi wejść i wyjść wraz z linkiem do zdjęcia z weryfikacji';


--
-- TOC entry 771 (class 1259 OID 88856)
-- Name: s26_t02_rejestr_zdarzen_id_zdarzenia_seq; Type: SEQUENCE; Schema: s26_rcp; Owner: proerp_db_user
--

CREATE SEQUENCE s26_rcp.s26_t02_rejestr_zdarzen_id_zdarzenia_seq
    AS integer
    START WITH 1
    INCREMENT BY 1
    NO MINVALUE
    NO MAXVALUE
    CACHE 1;


ALTER SEQUENCE s26_rcp.s26_t02_rejestr_zdarzen_id_zdarzenia_seq OWNER TO proerp_db_user;

--
-- TOC entry 4614 (class 0 OID 0)
-- Dependencies: 771
-- Name: s26_t02_rejestr_zdarzen_id_zdarzenia_seq; Type: SEQUENCE OWNED BY; Schema: s26_rcp; Owner: proerp_db_user
--

ALTER SEQUENCE s26_rcp.s26_t02_rejestr_zdarzen_id_zdarzenia_seq OWNED BY s26_rcp.s26_t02_rejestr_zdarzen.id_zdarzenia;


--
-- TOC entry 4385 (class 2604 OID 88837)
-- Name: s26_t01_identyfikatory id_identyfikatora; Type: DEFAULT; Schema: s26_rcp; Owner: proerp_db_user
--

ALTER TABLE ONLY s26_rcp.s26_t01_identyfikatory ALTER COLUMN id_identyfikatora SET DEFAULT nextval('s26_rcp.s26_t01_identyfikatory_id_identyfikatora_seq'::regclass);


--
-- TOC entry 4389 (class 2604 OID 88860)
-- Name: s26_t02_rejestr_zdarzen id_zdarzenia; Type: DEFAULT; Schema: s26_rcp; Owner: proerp_db_user
--

ALTER TABLE ONLY s26_rcp.s26_t02_rejestr_zdarzen ALTER COLUMN id_zdarzenia SET DEFAULT nextval('s26_rcp.s26_t02_rejestr_zdarzen_id_zdarzenia_seq'::regclass);


--
-- TOC entry 4602 (class 0 OID 88834)
-- Dependencies: 770
-- Data for Name: s26_t01_identyfikatory; Type: TABLE DATA; Schema: s26_rcp; Owner: proerp_db_user
--

COPY s26_rcp.s26_t01_identyfikatory (id_identyfikatora, id_pracownika, kod_pin, rfid_tag_1, rfid_tag_2, rfid_tag_3, czy_aktywny, uwagi, data_utworzenia, data_modyfikacji, utworzyl, zmodyfikowal) FROM stdin;
1	12	88080703299	04 78 59 60 B8 2A 81	04 B0 A1 6F BA 2A 81	04 AB A1 6F BA 2A 81	t	\N	2025-12-26 21:45:12.846459+00	2025-12-26 21:45:12.846459+00	SYSTEM_INIT	\N
2	9	\N	04 B3 A1 6F BA 2A 81	04 AA A1 6F BA 2A 81	04 A9 A1 6F BA 2A 81	t	\N	2025-12-26 21:45:12.846459+00	2025-12-26 21:45:12.846459+00	SYSTEM_INIT	\N
3	10	\N	04 BC A1 6F BA 2A 81	04 B2 A1 6F BA 2A 81	04 B5 A1 6F BA 2A 81	t	\N	2025-12-26 21:45:12.846459+00	2025-12-26 21:45:12.846459+00	SYSTEM_INIT	\N
\.


--
-- TOC entry 4604 (class 0 OID 88857)
-- Dependencies: 772
-- Data for Name: s26_t02_rejestr_zdarzen; Type: TABLE DATA; Schema: s26_rcp; Owner: proerp_db_user
--

COPY s26_rcp.s26_t02_rejestr_zdarzen (id_zdarzenia, id_pracownika, data_zdarzenia, typ_zdarzenia, metoda_weryfikacji, uzyty_identyfikator, status_autoryzacji, komunikat_bledu, url_zdjecia, id_urzadzenia, data_zapisu) FROM stdin;
1	\N	2025-12-27 04:46:59.409726+00	NIEZNANY	RFID	04 78 59 60 BB 2A 81	f	Nieznany identyfikator	\N	ESP32_BRAMA_1	2025-12-27 04:46:59.409726+00
2	\N	2025-12-27 04:47:32.310592+00	NIEZNANY	RFID	04 78 59 60 BB 2A 81	f	Nieznany identyfikator	\N	ESP32_BRAMA_1	2025-12-27 04:47:32.310592+00
3	\N	2025-12-27 04:49:55.327214+00	NIEZNANY	RFID	04 78 59 60 BB 2A 81	f	Nieznany identyfikator	\N	ESP32_BRAMA_1	2025-12-27 04:49:55.327214+00
4	\N	2025-12-27 04:55:52.789039+00	NIEZNANY	RFID	04AAA16FBA2A81	f	Nieznany identyfikator	\N	ESP32_BRAMA_1	2025-12-27 04:55:52.789039+00
\.


--
-- TOC entry 4615 (class 0 OID 0)
-- Dependencies: 769
-- Name: s26_t01_identyfikatory_id_identyfikatora_seq; Type: SEQUENCE SET; Schema: s26_rcp; Owner: proerp_db_user
--

SELECT pg_catalog.setval('s26_rcp.s26_t01_identyfikatory_id_identyfikatora_seq', 3, true);


--
-- TOC entry 4616 (class 0 OID 0)
-- Dependencies: 771
-- Name: s26_t02_rejestr_zdarzen_id_zdarzenia_seq; Type: SEQUENCE SET; Schema: s26_rcp; Owner: proerp_db_user
--

SELECT pg_catalog.setval('s26_rcp.s26_t02_rejestr_zdarzen_id_zdarzenia_seq', 4, true);


--
-- TOC entry 4399 (class 2606 OID 88844)
-- Name: s26_t01_identyfikatory s26_t01_identyfikatory_pkey; Type: CONSTRAINT; Schema: s26_rcp; Owner: proerp_db_user
--

ALTER TABLE ONLY s26_rcp.s26_t01_identyfikatory
    ADD CONSTRAINT s26_t01_identyfikatory_pkey PRIMARY KEY (id_identyfikatora);


--
-- TOC entry 4405 (class 2606 OID 88868)
-- Name: s26_t02_rejestr_zdarzen s26_t02_rejestr_zdarzen_pkey; Type: CONSTRAINT; Schema: s26_rcp; Owner: proerp_db_user
--

ALTER TABLE ONLY s26_rcp.s26_t02_rejestr_zdarzen
    ADD CONSTRAINT s26_t02_rejestr_zdarzen_pkey PRIMARY KEY (id_zdarzenia);


--
-- TOC entry 4401 (class 2606 OID 88846)
-- Name: s26_t01_identyfikatory uk_s26t01_pracownik; Type: CONSTRAINT; Schema: s26_rcp; Owner: proerp_db_user
--

ALTER TABLE ONLY s26_rcp.s26_t01_identyfikatory
    ADD CONSTRAINT uk_s26t01_pracownik UNIQUE (id_pracownika);


--
-- TOC entry 4394 (class 1259 OID 88855)
-- Name: idx_s26t01_pin; Type: INDEX; Schema: s26_rcp; Owner: proerp_db_user
--

CREATE INDEX idx_s26t01_pin ON s26_rcp.s26_t01_identyfikatory USING btree (kod_pin) WHERE (kod_pin IS NOT NULL);


--
-- TOC entry 4395 (class 1259 OID 88852)
-- Name: idx_s26t01_rfid_1; Type: INDEX; Schema: s26_rcp; Owner: proerp_db_user
--

CREATE INDEX idx_s26t01_rfid_1 ON s26_rcp.s26_t01_identyfikatory USING btree (rfid_tag_1) WHERE (rfid_tag_1 IS NOT NULL);


--
-- TOC entry 4396 (class 1259 OID 88853)
-- Name: idx_s26t01_rfid_2; Type: INDEX; Schema: s26_rcp; Owner: proerp_db_user
--

CREATE INDEX idx_s26t01_rfid_2 ON s26_rcp.s26_t01_identyfikatory USING btree (rfid_tag_2) WHERE (rfid_tag_2 IS NOT NULL);


--
-- TOC entry 4397 (class 1259 OID 88854)
-- Name: idx_s26t01_rfid_3; Type: INDEX; Schema: s26_rcp; Owner: proerp_db_user
--

CREATE INDEX idx_s26t01_rfid_3 ON s26_rcp.s26_t01_identyfikatory USING btree (rfid_tag_3) WHERE (rfid_tag_3 IS NOT NULL);


--
-- TOC entry 4402 (class 1259 OID 88874)
-- Name: idx_s26t02_data; Type: INDEX; Schema: s26_rcp; Owner: proerp_db_user
--

CREATE INDEX idx_s26t02_data ON s26_rcp.s26_t02_rejestr_zdarzen USING btree (data_zdarzenia);


--
-- TOC entry 4403 (class 1259 OID 88875)
-- Name: idx_s26t02_pracownik; Type: INDEX; Schema: s26_rcp; Owner: proerp_db_user
--

CREATE INDEX idx_s26t02_pracownik ON s26_rcp.s26_t02_rejestr_zdarzen USING btree (id_pracownika);


--
-- TOC entry 4408 (class 2620 OID 88876)
-- Name: s26_t01_identyfikatory trg_mod_s26_t01_identyfikatory; Type: TRIGGER; Schema: s26_rcp; Owner: proerp_db_user
--

CREATE TRIGGER trg_mod_s26_t01_identyfikatory BEFORE UPDATE ON s26_rcp.s26_t01_identyfikatory FOR EACH ROW EXECUTE FUNCTION public.fn_aktualizuj_date_modyfikacji();


--
-- TOC entry 4406 (class 2606 OID 88847)
-- Name: s26_t01_identyfikatory fk_s26t01_s01t05_pracownik; Type: FK CONSTRAINT; Schema: s26_rcp; Owner: proerp_db_user
--

ALTER TABLE ONLY s26_rcp.s26_t01_identyfikatory
    ADD CONSTRAINT fk_s26t01_s01t05_pracownik FOREIGN KEY (id_pracownika) REFERENCES s01_podmioty.s01_t05_osoby_zatrudnione(id_osoby_zatrudnionej) ON UPDATE CASCADE ON DELETE RESTRICT;


--
-- TOC entry 4407 (class 2606 OID 88869)
-- Name: s26_t02_rejestr_zdarzen fk_s26t02_s01t05_pracownik; Type: FK CONSTRAINT; Schema: s26_rcp; Owner: proerp_db_user
--

ALTER TABLE ONLY s26_rcp.s26_t02_rejestr_zdarzen
    ADD CONSTRAINT fk_s26t02_s01t05_pracownik FOREIGN KEY (id_pracownika) REFERENCES s01_podmioty.s01_t05_osoby_zatrudnione(id_osoby_zatrudnionej) ON UPDATE CASCADE ON DELETE SET NULL;


-- Completed on 2025-12-27 06:01:25

--
-- PostgreSQL database dump complete
--

\unrestrict 6wqBWKjDhJngXTmdcF0mlna0uwy78XhSYsP7WBuSrYlvpJkz4nk6a2liCQ4vdff

