class Order {
    String item;
    int qty;
    int price;

    Order(String item, int qty, int price) {
        this.item = item;
        this.qty = qty;
        this.price = price;
    }

    int total() {
        return qty * price;
    }
}

public class Prog {
    static String plural(int n, String word) {
        return n + " " + word + (n == 1 ? "" : "s");
    }

    public static void run() {
        Order o = new Order("lamp", 3, 20);
        System.out.println(plural(o.qty, o.item) + " at " + o.price + " = " + o.total());
        System.out.println(plural(1, "box") + ", " + plural(0, "box") + ", " + plural(2, "cat"));
        int tax = o.total() * 13 / 100;
        System.out.println("tax " + tax + ", total " + (o.total() + tax) + (o.total() > 50 ? " (free shipping)" : ""));
        String rows = "";
        for (int i = 1; i <= 3; i++) {
            rows = rows + "[" + i + ":" + i * i + "]";
        }
        System.out.println("rows " + rows + " end");
    }
}
