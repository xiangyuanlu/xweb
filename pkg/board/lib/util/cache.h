#ifndef XBOARD2_CACHE_H
#define XBOARD2_CACHE_H

#include <thread>
#include <mutex>
#include <chrono>
#include "handy/event_base.h"
#include <unordered_map>
#include <iostream>

namespace xbrother{
    namespace util{

        template<typename T>
        class cache:private handy::noncopyable{
        public:
            cache(){
                std::thread tmp([this]{
                    base_.runAt(time(NULL)*1000,[this]{this->clearCache();},1000);
                    base_.loop();
                });
                thread_.swap(tmp);
            }
            ~cache(){
                base_.exit();
                thread_.join();
            }

            T getCache(std::string key){
                std::lock_guard<std::mutex> lock(lock_);
                try{
                    return cache_.at(key).item_;
                }catch(...){
                }
                return T();
            }
            //ttl的缓存值默认单位为秒
            void addCache(std::string key,T item,int ttlSec=60){
                std::lock_guard<std::mutex> lock(lock_);
                cache_[key] = cacheItem(item,ttlSec);
            }
        private:
            struct cacheItem{
                T item_;
                std::chrono::time_point<std::chrono::system_clock> ttl_;
                cacheItem(T item,int ttl):item_(item),
                                          ttl_(std::chrono::system_clock::now()+=std::chrono::seconds(ttl)){}
            };
            void clearCache(){
                auto curTime = std::chrono::system_clock::now();
                std::lock_guard<std::mutex> l(lock_);
                for(auto c = cache_.begin();c != cache_.end();){
                    if(curTime >= c.second.ttl_){
                        c = cache_.erase(c);
                    }else{
                        c++;
                    }
                }
            }
            handy::EventBase base_;
            std::thread thread_;
            std::mutex lock_;
            std::unordered_map<std::string,cacheItem> cache_;
        };

        template<typename T>
        class cache<std::shared_ptr<T>>:private handy::noncopyable{
        public:
            static cache<std::shared_ptr<T>> &getCache(){
                static cache<std::shared_ptr<T>> gCache;
                return &gCache;
            }
            void start(){
                base_.runAt(time(NULL)*1000+1000, [this]{clearCache();},1000);
                base_.loop();
            }
            ~cache(){
                base_.exit();
            }
            std::shared_ptr<T> getCache(std::string key){
                std::lock_guard<std::mutex> l(lock_);
                try{
                    return cache_.at(key)->item_;
                }catch(...){}
                return std::shared_ptr<T>();
            }
            void addCache(std::string key,std::shared_ptr<T> value,int ttlSec=60){
                std::lock_guard<std::mutex> l(lock_);
                cache_[key] = std::shared_ptr<cacheItem>(new cacheItem(value,ttlSec));
            }
        private:
            struct cacheItem{
                std::shared_ptr<T> item_;
                std::chrono::time_point<std::chrono::system_clock> ttl_;
                cacheItem(std::shared_ptr<T> item,int ttl):item_(item),
                                                           ttl_(std::chrono::system_clock::now()+std::chrono::seconds(ttl)){}
            };
            void clearCache(){
                auto curTime = std::chrono::system_clock::now();
                std::lock_guard<std::mutex> l(lock_);
                for(auto c = cache_.begin();c != cache_.end();){
                    if(curTime >= c->second->ttl_){
                        c = cache_.erase(c);
                    }else{
                        c++;
                    }
                }
            }
            handy::EventBase base_;
            std::mutex lock_;
            std::unordered_map<std::string,std::shared_ptr<cacheItem>> cache_;
        };

        template<typename T>
        class cache<T *>:private handy::noncopyable{
        public:
            cache(){
                std::thread tmp([this]{
                    base_.runAt(time(NULL)*1000, [this]{clearCache();},1000);
                    base_.loop();
                });
                thread_.swap(tmp);
            }
            ~cache(){
                base_.exit();
                std::lock_guard<std::mutex> l(lock_);
                for_each(cache_.begin(),cache_.end(),[](const cacheItem &item){
                    delete(item.item_);
                });
                thread_.join();
            }
            T *getCache(std::string key){
                std::lock_guard<std::mutex> l(lock_);
                try{
                    auto rel = cache_.at(key);
                    return rel.item_;
                }catch(...){}
                return nullptr;
            }
            void addCache(std::string key ,T *value,int ttlSec=60){
                std::lock_guard<std::mutex> l(lock_);
                cache_[key] = cacheItem(value,ttlSec);
            }
        private:
            struct cacheItem{
                T* item_;
                std::chrono::time_point<std::chrono::system_clock> ttl_;
                cacheItem(T *item,int ttl):item_(item),
                                           ttl_(std::chrono::system_clock::now()+std::chrono::seconds(ttl)){}
                ~cacheItem(){if(item_) delete(item_);}
            };
            void clearCache(){
                auto curTime = std::chrono::system_clock::now();
                std::lock_guard<std::mutex> l(lock_);
                for(auto c = cache_.begin();c != cache_.end();){
                    if(curTime >= c.second.ttl_){
                        c = cache_.erase(c);
                        delete(c.second.item_);
                    }else{
                        c++;
                    }
                }
            }
            handy::EventBase base_;
            std::thread thread_;
            std::mutex lock_;
            std::unordered_map<std::string,cacheItem> cache_;
        };
    }
}

#endif //XBOARD2_CACHE_H
