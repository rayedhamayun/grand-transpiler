class Coupon {
    int percent;
    int minimum;

    Coupon(int percent, int minimum) {
        this.percent = percent;
        this.minimum = minimum;
    }
}

class Line {
    String product;
    int price;
    int qty;
    Line next;

    Line(String product, int price, int qty, Line next) {
        this.product = product;
        this.price = price;
        this.qty = qty;
        this.next = next;
    }
}

class Cart {
    Line first = null;
    int items = 0;

    Cart add(String product, int price, int qty) {
        for (Line line = first; line != null; line = line.next) {
            if (line.product.equals(product)) {
                line.qty += qty;
                items += qty;
                return this;
            }
        }
        first = new Line(product, price, qty, first);
        items += qty;
        return this;
    }

    int subtotal() {
        int total = 0;
        for (Line line = first; line != null; line = line.next) {
            total += line.price * line.qty;
        }
        return total;
    }

    int discountFor(Object d) {
        int sub = subtotal();
        if (d == null) {
            return 0;
        }
        if (d instanceof Integer) {
            return (Integer) d > sub ? sub : (Integer) d;
        }
        if (d instanceof String) {
            if (d.equals("HALF")) {
                return sub / 2;
            }
            if (d.equals("TENOFF")) {
                return 10;
            }
            return 0;
        }
        Coupon c = (Coupon) d;
        return sub >= c.minimum ? sub * c.percent / 100 : 0;
    }

    int total(Object d) {
        int t = subtotal() - discountFor(d);
        return t + t * 13 / 100;
    }
}

public class Prog {
    static String describe(Object d) {
        if (d == null) {
            return "no discount";
        }
        if (d instanceof Integer) {
            return d + " off";
        }
        if (d instanceof String) {
            return "code " + d;
        }
        return ((Coupon) d).percent + "% over " + ((Coupon) d).minimum;
    }

    static Object pick(int i) {
        if (i == 1) {
            return 15;
        }
        if (i == 2) {
            return "HALF";
        }
        if (i == 3) {
            return "TENOFF";
        }
        if (i == 4) {
            return "BOGUS";
        }
        if (i == 5) {
            return new Coupon(20, 50);
        }
        if (i == 6) {
            return new Coupon(50, 1000);
        }
        if (i == 7) {
            return 999;
        }
        return null;
    }

    public static void run() {
        Cart cart = new Cart();
        cart.add("pen", 3, 4).add("book", 25, 2).add("pen", 3, 1).add("bag", 40, 1);
        System.out.println(cart.items + " items, subtotal " + cart.subtotal());
        for (int i = 0; i < 8; i++) {
            Object d = pick(i);
            System.out.println(describe(d) + " -> " + cart.total(d));
        }
        Cart small = new Cart().add("gum", 1, 3);
        System.out.println(describe(pick(5)) + " on gum -> " + small.total(pick(5)) + ", " + small.total(pick(7)));
    }
}
