class Refund {
    String reason;

    Refund(String reason) {
        this.reason = reason;
    }
}

class Product {
    String name;
    int price;
    int count;
    Product next;

    Product(String name, int price, int count, Product next) {
        this.name = name;
        this.price = price;
        this.count = count;
        this.next = next;
    }
}

class Machine {
    int credit = 0;
    int sales = 0;
    Product products = null;

    void stock(String name, int price, int count) {
        products = new Product(name, price, count, products);
    }

    Product slot(String name) {
        for (Product p = products; p != null; p = p.next) {
            if (p.name.equals(name)) {
                return p;
            }
        }
        return null;
    }

    String insert(Object input) {
        if (input instanceof Integer) {
            int coin = (Integer) input;
            if (coin != 5 && coin != 10 && coin != 25) {
                return "rejected coin " + coin;
            }
            credit += coin;
            return "credit " + credit;
        }
        if (input instanceof Refund) {
            int back = credit;
            credit = 0;
            return "refund " + back + " (" + ((Refund) input).reason + ")";
        }
        String name = (String) input;
        if (name.equals("cancel")) {
            return insert(new Refund("cancelled"));
        }
        Product p = slot(name);
        if (p == null) {
            return "no product " + name;
        }
        if (p.count == 0) {
            return name + " sold out";
        }
        if (credit < p.price) {
            return "need " + (p.price - credit) + " more for " + name;
        }
        credit -= p.price;
        p.count--;
        sales++;
        return "vend " + name + ", change " + credit;
    }
}

public class Prog {
    static Object input(int i) {
        if (i == 0 || i == 1 || i == 7) {
            return 25;
        }
        if (i == 2 || i == 13) {
            return "cola";
        }
        if (i == 3) {
            return 3;
        }
        if (i == 4 || i == 11) {
            return 10;
        }
        if (i == 5 || i == 8) {
            return "chips";
        }
        if (i == 6) {
            return "gum";
        }
        if (i == 9) {
            return 5;
        }
        if (i == 10) {
            return "cancel";
        }
        if (i == 12) {
            return new Refund("door opened");
        }
        return "water";
    }

    static String describe(Object v) {
        if (v instanceof Integer) {
            return "coin " + v;
        }
        if (v instanceof String) {
            return "press " + v;
        }
        return "refund request";
    }

    public static void run() {
        Machine m = new Machine();
        m.stock("gum", 15, 0);
        m.stock("chips", 35, 2);
        m.stock("cola", 50, 1);
        for (int i = 0; i < 15; i++) {
            Object v = input(i);
            System.out.println(describe(v) + " -> " + m.insert(v));
        }
        System.out.println(m.sales + " sales, credit " + m.credit);
    }
}
