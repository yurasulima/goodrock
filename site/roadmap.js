// Дорожня карта для обох мов. Щоб оновити сайт, досить змінити тут стан механіки:
// '+' працює (якщо лише основа, так і пишемо: «базовий»), '~' частково, '-' попереду. Відсотки рахуються самі.
// Українські назви беремо з перекладу самого Bedrock (uk_UA.lang у Mojang/bedrock-samples).
(() => {
    'use strict';
    const PLAN = [
        ['Світ', 'World', [
            ['+', 'Примітивна генерація', 'Primitive generation'],
            ['+', 'День і ніч', 'Day and night'],
            ['+', 'Фази Місяця', 'Moon phases'],
            ['+', 'Базове освітлення', 'Basic lighting'],
            ['+', 'Збереження світу', 'World saving'],
            ['~', 'Рослинність', 'Vegetation'],
            ['~', 'Руди', 'Ores'],
            ['-', 'Генерація як у ванілі', 'Vanilla-like generation'],
            ['-', 'Біоми', 'Biomes'],
            ['-', 'Печери', 'Caves'],
            ['-', 'Погода', 'Weather'],
        ]],
        ['Виміри', 'Dimensions', [
            ['~', 'Верхній світ', 'Overworld'],
            ['-', 'Незер', 'Nether'],
            ['-', 'Енд', 'The End'],
            ['-', 'Портали', 'Portals'],
            ['-', 'Подорожі між вимірами', 'Travel between dimensions'],
        ]],
        ['Структури', 'Structures', [
            ['-', 'Села', 'Villages'],
            ['-', 'Підземелля', 'Dungeons'],
            ['-', 'Шахти', 'Mineshafts'],
            ['-', 'Храми', 'Temples'],
            ['-', 'Підводні руїни', 'Ocean ruins'],
            ['-', 'Стародавні міста', 'Ancient cities'],
            ['-', 'Камери випробувань', 'Trial chambers'],
            ['-', 'Незерські фортеці', 'Nether fortresses'],
            ['-', 'Міста Енду', 'End cities'],
        ]],
        ['Блоки', 'Blocks', [
            ['+', 'Базові будівельні блоки', 'Basic building blocks'],
            ['+', 'Складні форми', 'Complex shapes'],
            ['+', 'Двері', 'Doors'],
            ['~', 'Повний набір блоків', 'The full block set'],
            ['~', 'Джерела світла', 'Light sources'],
            ['-', 'Ліжка', 'Beds'],
            ['-', 'Таблички', 'Signs'],
            ['-', 'Декор', 'Decorations'],
            ['-', 'Окиснення міді', 'Copper oxidation'],
        ]],
        ['Фізика', 'Physics', [
            ['+', 'Течія води', 'Flowing water'],
            ['+', 'Блоки у воді', 'Waterlogging'],
            ['+', 'Викинуті предмети', 'Dropped items'],
            ['~', 'Колізії', 'Collisions'],
            ['-', 'Лава', 'Lava'],
            ['-', 'Вогонь', 'Fire'],
            ['-', 'Блоки, що падають', 'Falling blocks'],
            ['-', 'Вибухи', 'Explosions'],
        ]],
        ['Редстоун', 'Redstone', [
            ['-', 'Сигнал', 'Signal'],
            ['-', 'Перемикачі', 'Switches'],
            ['-', 'Поршні', 'Pistons'],
            ['-', 'Воронки', 'Hoppers'],
            ['-', 'Розподілювачі', 'Dispensers'],
            ['-', 'Спостерігачі', 'Observers'],
            ['-', 'Рейки', 'Rails'],
            ['-', 'Вібрації', 'Vibrations'],
        ]],
        ['Фермерство', 'Farming', [
            ['+', 'Грядки', 'Farmland'],
            ['+', 'Пшениця', 'Wheat'],
            ['-', 'Решта культур', 'The other crops'],
            ['-', 'Ріст дерев', 'Tree growth'],
            ['-', 'Кісткове борошно', 'Bone meal'],
            ['-', 'Тваринництво', 'Animal farming'],
            ['-', 'Бджільництво', 'Beekeeping'],
        ]],
        ['Гравець', 'Player', [
            ['+', 'Базове копання', 'Basic mining'],
            ['+', 'Здоров’я', 'Health'],
            ['+', 'Смерть і відродження', 'Death and respawn'],
            ['+', 'Базовий голод', 'Basic hunger'],
            ['~', 'Режими гри', 'Game modes'],
            ['~', 'Їжа', 'Food'],
            ['-', 'Дихання під водою', 'Breath under water'],
            ['-', 'Досвід', 'Experience'],
            ['-', 'Сон', 'Sleeping'],
            ['-', 'Скіни', 'Skins'],
            ['-', 'Досягнення', 'Achievements'],
        ]],
        ['Предмети', 'Items', [
            ['+', 'Базовий інвентар', 'Basic inventory'],
            ['+', 'Базові інструменти', 'Basic tools'],
            ['+', 'Зношування', 'Durability'],
            ['~', 'Повний набір предметів', 'The full item set'],
            ['~', 'Відра', 'Buckets'],
            ['~', 'Мапи', 'Maps'],
            ['-', 'Друга рука', 'Off hand'],
            ['-', 'Книги', 'Books'],
            ['-', 'Компас', 'Compass'],
            ['-', 'Вудка', 'Fishing rod'],
        ]],
        ['Сховища', 'Storage', [
            ['+', 'Скрині', 'Chests'],
            ['+', 'Скрині Ендеру', 'Ender chests'],
            ['~', 'Рами', 'Item frames'],
            ['-', 'Бочки', 'Barrels'],
            ['-', 'Ящики шалкерів', 'Shulker boxes'],
            ['-', 'Торбинки', 'Bundles'],
        ]],
        ['Крафт', 'Crafting', [
            ['+', 'Базовий крафт', 'Basic crafting'],
            ['+', 'Книга рецептів', 'Recipe book'],
            ['+', 'Базове плавлення', 'Basic smelting'],
            ['~', 'Усі рецепти', 'All recipes'],
            ['-', 'Решта печей', 'The other furnaces'],
            ['-', 'Каменеріз', 'Stonecutter'],
            ['-', 'Ковальство', 'Smithing'],
            ['-', 'Ремонт', 'Repairing'],
        ]],
        ['Магія', 'Magic', [
            ['-', 'Зачарування', 'Enchanting'],
            ['-', 'Зілля', 'Potions'],
            ['-', 'Ефекти', 'Status effects'],
            ['-', 'Маяк', 'Beacon'],
            ['-', 'Тотем безсмертя', 'Totem of undying'],
        ]],
        ['Моби', 'Mobs', [
            ['+', 'Базовий рух мобів', 'Basic mob movement'],
            ['~', 'Поява й зникнення', 'Spawning and despawning'],
            ['~', 'Пошук шляху', 'Pathfinding'],
            ['~', 'Мирні моби', 'Passive mobs'],
            ['~', 'Ворожі моби', 'Hostile mobs'],
            ['-', 'Нейтральні моби', 'Neutral mobs'],
            ['-', 'Водні моби', 'Water mobs'],
            ['-', 'Големи', 'Golems'],
            ['-', 'Розведення', 'Breeding'],
            ['-', 'Приручення', 'Taming'],
        ]],
        ['Селяни', 'Villagers', [
            ['-', 'Професії', 'Professions'],
            ['-', 'Торгівля', 'Trading'],
            ['-', 'Розклад дня', 'Daily routine'],
            ['-', 'Наскоки', 'Raids'],
            ['-', 'Мандрівний крамар', 'Wandering trader'],
        ]],
        ['Бій', 'Combat', [
            ['+', 'Базовий ближній бій', 'Basic melee combat'],
            ['~', 'Зброя', 'Weapons'],
            ['~', 'Здобич', 'Loot'],
            ['-', 'Критичні удари', 'Critical hits'],
            ['-', 'Броня', 'Armor'],
            ['-', 'Щит', 'Shield'],
            ['-', 'Луки', 'Bows'],
            ['-', 'Снаряди', 'Projectiles'],
        ]],
        ['Боси', 'Bosses', [
            ['-', 'Дракон Ендеру', 'Ender Dragon'],
            ['-', 'Візер', 'Wither'],
            ['-', 'Боронитель', 'Warden'],
            ['-', 'Древній страж', 'Elder Guardian'],
        ]],
        ['Транспорт', 'Transport', [
            ['-', 'Човни', 'Boats'],
            ['-', 'Вагонетки', 'Minecarts'],
            ['-', 'Їзда верхи', 'Riding'],
            ['-', 'Елітри', 'Elytra'],
        ]],
        ['Сервер', 'Server', [
            ['+', 'Вхід з акаунтом Microsoft', 'Microsoft account login'],
            ['+', 'Чат', 'Chat'],
            ['+', 'Збереження гравців', 'Player saving'],
            ['+', 'Налаштування у файлі', 'Settings file'],
            ['~', 'Команди', 'Commands'],
            ['-', 'Правила гри', 'Game rules'],
            ['-', 'Табло', 'Scoreboard'],
            ['-', 'Права', 'Permissions'],
            ['-', 'Вайтлист', 'Whitelist'],
            ['-', 'Пакети ресурсів', 'Resource packs'],
        ]],
        ['Моди', 'Mods', [
            ['+', 'Свої світи', 'Custom worlds'],
            ['+', 'Свої команди', 'Custom commands'],
            ['+', 'Картинки на мапах', 'Pictures on maps'],
            ['~', 'Керування світом', 'World control'],
            ['-', 'Події', 'Events'],
            ['-', 'Свої блоки', 'Custom blocks'],
            ['-', 'Свої предмети', 'Custom items'],
            ['-', 'Свої моби', 'Custom mobs'],
            ['-', 'Моди на JavaScript', 'JavaScript mods'],
        ]],
    ];

    const root = document.getElementById('plan');
    if (!root) return;
    const uk = document.documentElement.lang === 'uk';
    const STATES = [['+', 'done', uk ? 'Вже є' : 'Done'], ['~', 'now', uk ? 'Частково' : 'Partial'], ['-', 'next', uk ? 'Попереду' : 'Ahead']];
    const count = (items, sign) => items.filter(item => item[0] === sign).length;
    const percent = (part, all) => Math.round(part / all * 100) + '%';
    const cube = state => `<svg class="${state}" aria-hidden="true"><use href="#cube-${state}"/></svg>`;

    const every = PLAN.flatMap(group => group[2]);
    const totals = STATES.map(([sign, state, label]) => {
        const n = count(every, sign);
        return `<li>${cube(state)}<div><b>${n}</b><span>${label}</span></div></li>`;
    }).join('');

    const group = ([ukName, enName, items]) => {
        const done = count(items, '+'), partial = count(items, '~');
        const said = uk ? `вже є ${done} з ${items.length}, частково ${partial}` : `${done} of ${items.length} done, ${partial} partial`;
        const sorted = STATES.flatMap(state => items.filter(item => item[0] === state[0]).map(item => [state, item]));
        return `<details><summary><b>${uk ? ukName : enName}</b><span class="cells" role="img" aria-label="${said}">${
            sorted.map(([state]) => `<i class="${state[1]}"></i>`).join('')}</span><em>${percent(done, items.length)}</em></summary><ul>${
            sorted.map(([state, item]) => `<li>${cube(state[1])}<span>${uk ? item[1] : item[2]}</span><small>${state[2]}</small></li>`).join('')
        }</ul></details>`;
    };
    const half = Math.ceil(PLAN.length / 2);
    root.innerHTML = `<div class="total"><p><b>${percent(count(every, '+'), every.length)}</b> ${uk ? 'списку вже працює' : 'of the list already works'}</p><ul>${totals}</ul></div>
        <div class="groups-plan"><div>${PLAN.slice(0, half).map(group).join('')}</div><div>${PLAN.slice(half).map(group).join('')}</div></div>`;
})();
