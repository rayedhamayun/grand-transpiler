class Item {
    String name;
    int qty;
    int price;
    String note = "";
    Item next = null;

    Item(String name, int qty, int price) {
        this.name = name;
        this.qty = qty;
        this.price = price;
    }
}

class Order {
    String name;
    int amount;
    Order next;

    Order(String name, int amount, Order next) {
        this.name = name;
        this.amount = amount;
        this.next = next;
    }
}

class Inventory {
    Item head = null;
    int count = 0;

    Item add(String name, int qty, int price) {
        Item item = new Item(name, qty, price);
        item.next = head;
        head = item;
        count++;
        return item;
    }

    Item find(String name) {
        for (Item i = head; i != null; i = i.next) {
            if (i.name.equals(name)) {
                return i;
            }
        }
        return null;
    }

    Object sell(String name, int amount) {
        Item item = find(name);
        if (item == null) {
            return "unknown item " + name;
        }
        if (item.qty < amount) {
            return "only " + item.qty + " " + name + " left";
        }
        item.qty -= amount;
        return amount * item.price;
    }

    void restock(String name, int amount) {
        Item item = find(name);
        if (item != null) {
            item.qty += amount;
            item.note = "restocked " + amount;
        }
    }

    int value() {
        int total = 0;
        for (Item i = head; i != null; i = i.next) {
            total += i.qty * i.price;
        }
        return total;
    }

    String report() {
        String out = "";
        for (Item i = head; i != null; i = i.next) {
            out = out + i.name + ":" + i.qty + (i.note.equals("") ? "" : " (" + i.note + ")") + "; ";
        }
        return out;
    }

    String lowStock(int limit) {
        String out = "";
        for (Item i = head; i != null; i = i.next) {
            if (i.qty < limit) {
                out = out + i.name + " ";
            }
        }
        return out.equals("") ? "none" : out;
    }
}

public class Prog {
    static String receipt(Object r) {
        return r instanceof Integer ? "paid " + r : "error: " + r;
    }

    public static void run() {
        Inventory inv = new Inventory();
        inv.add("apple", 10, 3);
        inv.add("pear", 4, 5);
        inv.add("fig", 0, 12);
        System.out.println(inv.report());
        System.out.println(receipt(inv.sell("apple", 3)));
        System.out.println(receipt(inv.sell("pear", 9)));
        System.out.println(receipt(inv.sell("kiwi", 1)));
        inv.restock("fig", 6);
        System.out.println(receipt(inv.sell("fig", 2)));
        System.out.println(inv.report());
        System.out.println(inv.value() + " " + inv.lowStock(5));
        Order orders = new Order("apple", 2, new Order("fig", 5, new Order("pear", 4, new Order("plum", 1, new Order("apple", 1, null)))));
        int revenue = 0;
        int failures = 0;
        for (; orders != null; orders = orders.next) {
            Object r = inv.sell(orders.name, orders.amount);
            if (r instanceof Integer) {
                revenue += (Integer) r;
            } else {
                failures++;
                System.out.println("  " + r);
            }
        }
        System.out.println(revenue + " revenue, " + failures + " failed");
        System.out.println(inv.report() + inv.lowStock(1));
    }
}
