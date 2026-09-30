## Description de la proposition de choix du matériel 

La carte utilisé pour le mcu n'a pas de datasheet précise, donc voici le lien du repos GitHub de cette carte :

github.com/WeActStudio/WeActStudio.STM32WB55CoreBoard/

Ensuite, on peut également aussi trouver ci-joint le lien vers l'explication de la board sur zephyr : 

docs.zephyrproject.org/latest/boards/weact/stm32wb55_core/doc/index.html

La carte de l'IMU n'a pas de datasheet fournit, peut etre la demander au vendeur sur cette annonce : 

https://fr.aliexpress.com/item/1005009439043165.html?spm=a2g0o.productlist.main.25.3b0a221fWdgUE7&algo_pvid=9f571654-dfaf-44b8-9e41-ddbdbc391b3a&algo_exp_id=9f571654-dfaf-44b8-9e41-ddbdbc391b3a-24&pdp_ext_f=%7B%22order%22%3A%2267%22%2C%22spu_best_type%22%3A%22price%22%2C%22eval%22%3A%221%22%2C%22fromPage%22%3A%22search%22%7D&pdp_npi=6%40dis%21EUR%215.88%215.89%21%21%2143.68%2143.68%21%400b8848bf17908029329872386e0cd8%2112000049100125642%21sea%21FR%210%21ABX%211%210%21n_tag%3A-29910%3Bd%3Ada8e857%3Bm03_new_user%3A-29895&curPageLogUid=l4Gepr6nPqoE&utparam-url=scene%3Asearch%7Cquery_from%3A%7Cx_object_id%3A1005009439043165%7C_p_origin_prod%3A

## Archi

Toute l'architecture HW serait construite sur la base de l'assemblage de plusieurs petit pcb sur une base commune personnalisé qui permettrait d'avoir un plan de masse commun pour éviter le bruit et permettrait d'ajouter un pont diviseur afin de mesurer la batterie et d'installer des ports pour les options, debug, etc etc 
