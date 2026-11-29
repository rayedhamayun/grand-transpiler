class Box {
    Object value;
    Box next;

    Box(Object value, Box next) {
        this.value = value;
        this.next = next;
    }
}

class Coin {
    int cents;

    Coin(int cents) {
        this.cents = cents;
    }

    int value() {
        return cents;
    }
}

class Bill {
    int dollars;

    Bill(int dollars) {
        this.dollars = dollars;
    }

    int value() {
        return dollars * 100;
    }
}

public class Prog {
    static int worth(Object v) {
        if (v instanceof Integer) {
            return (Integer) v;
        }
        if (v instanceof Coin) {
            return ((Coin) v).value();
        }
        return ((Bill) v).value();
    }

    public static void run() {
        Box wallet = new Box(25, new Box(new Coin(10), new Box(new Bill(5), new Box(3, null))));
        int total = 0;
        while (wallet != null) {
            total += worth(wallet.value);
            wallet = wallet.next;
        }
        System.out.println(total);
        System.out.println(worth(new Bill(2)) - worth(new Coin(1)) - worth(4));
    }
}
